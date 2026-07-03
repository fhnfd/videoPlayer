#include "FFmpegDecoder.h"
#include "utils/HWAccelHelper.h"
#include "utils/FFmpegLog.h"
#include <QDebug>
#include <cmath>

FFmpegDecoder::FFmpegDecoder(QObject* parent)
    : QObject(nullptr)
{
    Q_UNUSED(parent);
    m_decodeThread = new QThread();
    moveToThread(m_decodeThread);
}

FFmpegDecoder::~FFmpegDecoder()
{
    close();
    m_decodeThread->quit();
    m_decodeThread->wait();
    delete m_decodeThread;
}

bool FFmpegDecoder::open(const QString& filePath)
{
    close();

    QByteArray pathBytes = filePath.toUtf8();
    int ret = avformat_open_input(&m_formatCtx, pathBytes.constData(), nullptr, nullptr);
    if (ret < 0) {
        emit errorOccurred(QString("Cannot open file: %1").arg(filePath));
        return false;
    }

    ret = avformat_find_stream_info(m_formatCtx, nullptr);
    if (ret < 0) {
        emit errorOccurred("Cannot find stream info");
        releaseResources();
        return false;
    }

    // 查找视频流和音频流
    m_videoStreamIndex = av_find_best_stream(m_formatCtx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    m_audioStreamIndex = av_find_best_stream(m_formatCtx, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);

    if (m_videoStreamIndex < 0) {
        emit errorOccurred("No video stream found");
        releaseResources();
        return false;
    }

    AVStream* videoStream = m_formatCtx->streams[m_videoStreamIndex];
    m_videoWidth = videoStream->codecpar->width;
    m_videoHeight = videoStream->codecpar->height;
    m_videoTimeBase = videoStream->time_base;

    // 计算帧率
    if (videoStream->avg_frame_rate.num > 0 && videoStream->avg_frame_rate.den > 0) {
        m_frameRate = av_q2d(videoStream->avg_frame_rate);
    } else {
        m_frameRate = 30.0;
    }

    // 计算时长
    if (m_formatCtx->duration > 0) {
        m_durationMs = m_formatCtx->duration / 1000;
    } else if (videoStream->duration > 0) {
        m_durationMs = videoStream->duration * av_q2d(m_videoTimeBase) * 1000;
    }

    // 初始化视频解码器：按期望模式尝试。
    // 期望硬件时尝试硬件解码，失败则回退软件并标记 hwDecodeFailed（QML 据此禁用硬件选项）；
    // 期望软件时直接走软件路径（不尝试硬件，hwDecodeFailed 保持 false，硬件选项仍可切回）。
    m_hwDecodeFailed.store(false, std::memory_order_relaxed);
    if (m_preferredDecodeMode.load(std::memory_order_relaxed) == Hardware) {
        if (!tryHardwareDecode(m_videoStreamIndex)) {
            m_hwDecodeFailed.store(true, std::memory_order_relaxed);
            FFmpegLog::log("Hardware decode failed, falling back to software decode", FFmpegLog::Warning);
            if (!fallbackToSoftwareDecode(m_videoStreamIndex)) {
                emit errorOccurred("Cannot initialize video decoder");
                releaseResources();
                return false;
            }
        }
    } else {
        if (!fallbackToSoftwareDecode(m_videoStreamIndex)) {
            emit errorOccurred("Cannot initialize video decoder");
            releaseResources();
            return false;
        }
    }

    // 初始化音频解码器
    if (m_audioStreamIndex >= 0) {
        if (!initAudioDecoder(m_audioStreamIndex)) {
            FFmpegLog::log("Cannot initialize audio decoder, playing without audio", FFmpegLog::Warning);
            m_audioStreamIndex = -1;
        }
    }

    emit durationChanged(m_durationMs);
    emit decodeModeChanged(m_decodeMode.load());
    emit hwDecodeAvailableChanged(!m_hwDecodeFailed.load(std::memory_order_relaxed));

    m_positionMs = 0;
    m_playState = Loaded;
    emit playStateChanged(Loaded);

    return true;
}

bool FFmpegDecoder::tryHardwareDecode(int streamIndex)
{
    AVHWDeviceType hwType = HWAccelHelper::detectBestDeviceType();
    if (hwType == AV_HWDEVICE_TYPE_NONE) {
        return false;
    }

    AVStream* stream = m_formatCtx->streams[streamIndex];
    const AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!codec) {
        return false;
    }

    // 查找硬件解码器
    const AVCodec* hwCodec = nullptr;
    if (hwType == AV_HWDEVICE_TYPE_D3D11VA) {
        hwCodec = avcodec_find_decoder_by_name("h264_d3d11va");
        if (!hwCodec) hwCodec = avcodec_find_decoder_by_name("hevc_d3d11va");
    }
    if (!hwCodec && hwType == AV_HWDEVICE_TYPE_DXVA2) {
        hwCodec = avcodec_find_decoder_by_name("h264_dxva2");
        if (!hwCodec) hwCodec = avcodec_find_decoder_by_name("hevc_dxva2");
    }
    if (!hwCodec) {
        hwCodec = codec;
    }

    m_videoCodecCtx = avcodec_alloc_context3(hwCodec);
    if (!m_videoCodecCtx) {
        return false;
    }

    avcodec_parameters_to_context(m_videoCodecCtx, stream->codecpar);

    // 创建硬件设备上下文
    int ret = av_hwdevice_ctx_create(&m_hwDeviceCtx, hwType, nullptr, nullptr, 0);
    if (ret < 0) {
        char errBuf[128];
        av_strerror(ret, errBuf, sizeof(errBuf));
        FFmpegLog::log(QString("HW device creation failed: %1").arg(errBuf), FFmpegLog::Warning);
        avcodec_free_context(&m_videoCodecCtx);
        return false;
    }

    m_videoCodecCtx->hw_device_ctx = av_buffer_ref(m_hwDeviceCtx);

    ret = avcodec_open2(m_videoCodecCtx, hwCodec, nullptr);
    if (ret < 0) {
        char errBuf[128];
        av_strerror(ret, errBuf, sizeof(errBuf));
        FFmpegLog::log(QString("HW codec open failed: %1").arg(errBuf), FFmpegLog::Warning);
        av_buffer_unref(&m_hwDeviceCtx);
        avcodec_free_context(&m_videoCodecCtx);
        return false;
    }

    m_decodeMode = Hardware;
    FFmpegLog::log("Hardware decoding initialized successfully", FFmpegLog::Info);
    return true;
}

bool FFmpegDecoder::fallbackToSoftwareDecode(int streamIndex)
{
    AVStream* stream = m_formatCtx->streams[streamIndex];
    const AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!codec) {
        return false;
    }

    m_videoCodecCtx = avcodec_alloc_context3(codec);
    if (!m_videoCodecCtx) {
        return false;
    }

    avcodec_parameters_to_context(m_videoCodecCtx, stream->codecpar);

    int ret = avcodec_open2(m_videoCodecCtx, codec, nullptr);
    if (ret < 0) {
        avcodec_free_context(&m_videoCodecCtx);
        return false;
    }

    m_decodeMode = Software;
    FFmpegLog::log("Software decoding initialized", FFmpegLog::Info);
    return true;
}

bool FFmpegDecoder::initAudioDecoder(int streamIndex)
{
    AVStream* stream = m_formatCtx->streams[streamIndex];
    const AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!codec) {
        return false;
    }

    m_audioCodecCtx = avcodec_alloc_context3(codec);
    if (!m_audioCodecCtx) {
        return false;
    }

    avcodec_parameters_to_context(m_audioCodecCtx, stream->codecpar);

    int ret = avcodec_open2(m_audioCodecCtx, codec, nullptr);
    if (ret < 0) {
        avcodec_free_context(&m_audioCodecCtx);
        return false;
    }

    // 初始化重采样器
    AVChannelLayout outLayout;
    av_channel_layout_default(&outLayout, 2);

    ret = swr_alloc_set_opts2(&m_swrCtx,
        &outLayout, AV_SAMPLE_FMT_S16, 44100,
        &m_audioCodecCtx->ch_layout, m_audioCodecCtx->sample_fmt, m_audioCodecCtx->sample_rate,
        0, nullptr);

    if (ret < 0 || !m_swrCtx) {
        avcodec_free_context(&m_audioCodecCtx);
        return false;
    }

    swr_init(m_swrCtx);
    return true;
}

void FFmpegDecoder::initAudioFilter()
{
    if (m_audioFilterInitialized) return;

    m_audioFilterGraph = avfilter_graph_alloc();
    if (!m_audioFilterGraph) return;

    const AVFilter* abuffersrc = avfilter_get_by_name("abuffer");
    const AVFilter* abuffersink = avfilter_get_by_name("abuffersink");
    if (!abuffersrc || !abuffersink) {
        avfilter_graph_free(&m_audioFilterGraph);
        return;
    }

    // 创建 abuffer 源
    char args[512];
    snprintf(args, sizeof(args),
        "time_base=%d/%d:sample_rate=%d:sample_fmt=%s:channel_layout=stereo",
        1, 44100,
        44100,
        av_get_sample_fmt_name(AV_SAMPLE_FMT_S16));
    avfilter_graph_create_filter(&m_audioSrcCtx, abuffersrc, "in", args, nullptr, m_audioFilterGraph);

    // 创建 atempo 滤镜（用当前倍速初始化，避免重新加载/切换编码后音频倍速丢失）
    AVFilterContext* atempoCtx = nullptr;
    char tempoArg[32];
    snprintf(tempoArg, sizeof(tempoArg), "tempo=%.2f", m_playbackRate.load(std::memory_order_relaxed));
    avfilter_graph_create_filter(&atempoCtx, avfilter_get_by_name("atempo"), "atempo", tempoArg, nullptr, m_audioFilterGraph);

    // 创建 abuffersink
    avfilter_graph_create_filter(&m_audioSinkCtx, abuffersink, "out", nullptr, nullptr, m_audioFilterGraph);

    avfilter_link(m_audioSrcCtx, 0, atempoCtx, 0);
    avfilter_link(atempoCtx, 0, m_audioSinkCtx, 0);
    avfilter_graph_config(m_audioFilterGraph, nullptr);

    m_audioFilterInitialized = true;
}

void FFmpegDecoder::close()
{
    stop();
    releaseResources();
}

void FFmpegDecoder::play()
{
    if (m_playState == Loaded || m_playState == Paused) {
        m_playState = Playing;
        emit playStateChanged(Playing);

        if (!m_running) {
            m_running = true;
            m_decodeThread->start();
            QMetaObject::invokeMethod(this, "decodeLoop", Qt::QueuedConnection);
        }
    }
}

void FFmpegDecoder::pause()
{
    if (m_playState == Playing) {
        m_playState = Paused;
        emit playStateChanged(Paused);
    }
}

void FFmpegDecoder::stop()
{
    m_running = false;
    if (m_playState != Stopped) {
        m_playState = Stopped;
        emit playStateChanged(Stopped);
    }
    // 等待解码线程退出，确保 releaseResources() 不会与 decodeLoop 并发访问 FFmpeg 上下文。
    // 修复前：stop() 只置 m_running=false 立即返回，close()→releaseResources() 可能在
    // 解码线程仍在 decodeLoop 时释放 m_formatCtx/m_videoCodecCtx，导致崩溃或新文件无声音
    // （旧 decodeLoop 继续在新上下文上运行，audioDecoder 状态错乱）。
    if (m_decodeThread && m_decodeThread->isRunning()) {
        m_decodeThread->quit();
        // 本地文件 av_read_frame 通常 <1ms 返回，2s 超时足够；超时则放弃等待（避免死锁）
        m_decodeThread->wait(2000);
    }
}

void FFmpegDecoder::seek(qint64 positionMs)
{
    m_seekTarget = positionMs;
    m_seekRequested = true;
}

void FFmpegDecoder::setRate(double rate)
{
    m_playbackRate = rate;
    if (m_audioFilterInitialized && m_audioFilterGraph) {
        char tempoStr[32];
        snprintf(tempoStr, sizeof(tempoStr), "%.2f", rate);
        avfilter_graph_send_command(m_audioFilterGraph, "atempo", "tempo", tempoStr, nullptr, 0, 0);
    }
}

void FFmpegDecoder::setQuality(int targetHeight)
{
    // 仅记录目标高度；解码线程会在下一帧 sws 阶段检测并按需重建上下文。
    // 不在此处触碰 sws 资源（跨线程，避免与解码线程竞争）。
    m_targetHeight.store(targetHeight, std::memory_order_relaxed);
}

qint64 FFmpegDecoder::ptsToMs(int64_t pts, AVRational timeBase)
{
    if (pts == AV_NOPTS_VALUE) return 0;
    return (qint64)(av_q2d(timeBase) * pts * 1000);
}

QImage FFmpegDecoder::currentFrame() const
{
    QMutexLocker locker(&m_frameMutex);
    return m_currentFrame;
}

QByteArray FFmpegDecoder::audioData() const
{
    QMutexLocker locker(&m_frameMutex);
    QByteArray data = m_audioBuffer;
    m_audioBuffer.clear();
    return data;
}

void FFmpegDecoder::decodeLoop()
{
    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    AVFrame* swFrame = av_frame_alloc();

    // 初始化 sws 上下文
    if (m_decodeMode == Software) {
        m_swsCtx = sws_getContext(
            m_videoWidth, m_videoHeight, m_videoCodecCtx->pix_fmt,
            m_videoWidth, m_videoHeight, AV_PIX_FMT_RGB32,
            SWS_BILINEAR, nullptr, nullptr, nullptr);
        m_swsDstW = m_videoWidth;
        m_swsDstH = m_videoHeight;

        int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB32, m_videoWidth, m_videoHeight, 1);
        uint8_t* buffer = (uint8_t*)av_malloc(numBytes);
        av_image_fill_arrays(swFrame->data, swFrame->linesize, buffer, AV_PIX_FMT_RGB32, m_videoWidth, m_videoHeight, 1);
        swFrame->format = AV_PIX_FMT_RGB32;
        swFrame->width = m_videoWidth;
        swFrame->height = m_videoHeight;
    }

    // 初始化音频滤镜
    if (m_audioStreamIndex >= 0) {
        initAudioFilter();
    }

    double videoPtsPerFrame = 0;
    if (m_frameRate > 0) {
        videoPtsPerFrame = 1000.0 / m_frameRate;
    }

    qint64 lastFrameTime = 0;
    QElapsedTimer elapsedTimer;
    elapsedTimer.start();

    while (m_running) {
        // 处理暂停
        if (m_playState == Paused) {
            QThread::msleep(10);
            continue;
        }

        // 处理 seek
        if (m_seekRequested) {
            int64_t seekTarget = m_seekTarget.load() * 1000;
            int streamIndex = m_videoStreamIndex >= 0 ? m_videoStreamIndex : m_audioStreamIndex;
            if (streamIndex >= 0) {
                AVRational timeBase = m_formatCtx->streams[streamIndex]->time_base;
                int64_t seekPts = av_rescale_q(seekTarget, AV_TIME_BASE_Q, timeBase);
                av_seek_frame(m_formatCtx, streamIndex, seekPts, AVSEEK_FLAG_BACKWARD);
                avcodec_flush_buffers(m_videoCodecCtx);
                if (m_audioCodecCtx) {
                    avcodec_flush_buffers(m_audioCodecCtx);
                }
            }
            m_positionMs = m_seekTarget.load();
            m_seekRequested = false;
            lastFrameTime = elapsedTimer.elapsed();
            emit positionChanged(m_positionMs);
        }

        // 读取帧
        int ret = av_read_frame(m_formatCtx, packet);
        if (ret < 0) {
            if (ret == AVERROR_EOF) {
                emit playbackFinished();
                m_playState = Stopped;
                emit playStateChanged(Stopped);
                break;
            }
            continue;
        }

        bool isVideo = (packet->stream_index == m_videoStreamIndex);
        bool isAudio = (packet->stream_index == m_audioStreamIndex);

        if (isVideo) {
            QImage img;
            if (decodeVideoFrame(packet, img)) {
                if (!img.isNull()) {
                    QMutexLocker locker(&m_frameMutex);
                    m_currentFrame = img;
                }
                emit frameReady();

                // 更新播放位置（优先使用 frame->pts 显示顺序，避免 B 帧重排序导致位置回退）
                qint64 framePtsMs = m_lastFramePtsMs.load();
                if (framePtsMs >= 0) {
                    m_positionMs = framePtsMs;
                } else if (packet->pts != AV_NOPTS_VALUE) {
                    m_positionMs = ptsToMs(packet->pts, m_formatCtx->streams[m_videoStreamIndex]->time_base);
                } else {
                    m_positionMs += (qint64)videoPtsPerFrame;
                }
                emit positionChanged(m_positionMs);
            }
        } else if (isAudio) {
            if (decodeAudioFrame(packet)) {
                emit audioReady();
            }
        }

        av_packet_unref(packet);

        // 帧率控制（按倍速调整每帧间隔）
        if (isVideo) {
            double rate = m_playbackRate.load();
            if (rate < 0.01) rate = 0.01; // 防止除零
            qint64 elapsed = elapsedTimer.elapsed();
            qint64 targetTime = lastFrameTime + (qint64)(videoPtsPerFrame / rate);
            qint64 sleepTime = targetTime - elapsed;
            if (sleepTime > 0 && sleepTime < 500) {
                QThread::msleep(sleepTime);
            }
            lastFrameTime = elapsedTimer.elapsed();
        }
    }

    av_frame_free(&frame);
    av_frame_free(&swFrame);
    av_packet_free(&packet);

    if (m_swsCtx) {
        sws_freeContext(m_swsCtx);
        m_swsCtx = nullptr;
    }

    m_running = false;
}

bool FFmpegDecoder::decodeVideoFrame(AVPacket* packet, QImage& outImage)
{
    int ret = avcodec_send_packet(m_videoCodecCtx, packet);
    if (ret < 0) return false;

    AVFrame* frame = av_frame_alloc();
    ret = avcodec_receive_frame(m_videoCodecCtx, frame);
    if (ret < 0) {
        av_frame_free(&frame);
        return false;
    }

    // 记录解码后帧的 pts（显示顺序），供 decodeLoop 更新播放位置
    if (frame->pts != AV_NOPTS_VALUE) {
        m_lastFramePtsMs.store(ptsToMs(frame->pts, m_videoTimeBase), std::memory_order_relaxed);
    } else if (frame->best_effort_timestamp != AV_NOPTS_VALUE) {
        m_lastFramePtsMs.store(ptsToMs(frame->best_effort_timestamp, m_videoTimeBase), std::memory_order_relaxed);
    }

    if (m_decodeMode == Software) {
        // 软件解码：YUV → RGB（按目标画质降采样）
        int srcW = frame->width, srcH = frame->height;
        int targetH = m_targetHeight.load(std::memory_order_relaxed);
        int outW = srcW, outH = srcH;
        if (targetH > 0 && targetH < srcH) {
            outH = targetH;
            outW = srcW * targetH / srcH;
            outW &= ~1; outH &= ~1;       // 保证偶数（libswscale 要求）
            if (outW < 2) outW = 2;
            if (outH < 2) outH = 2;
        }
        // 目标分辨率变化时重建 sws（同线程，安全）
        if (!m_swsCtx || m_swsDstW != outW || m_swsDstH != outH) {
            if (m_swsCtx) sws_freeContext(m_swsCtx);
            m_swsCtx = sws_getContext(
                srcW, srcH, m_videoCodecCtx->pix_fmt,
                outW, outH, AV_PIX_FMT_RGB32,
                SWS_BILINEAR, nullptr, nullptr, nullptr);
            m_swsDstW = outW; m_swsDstH = outH;
        }
        if (m_swsCtx) {
            AVFrame* rgbFrame = av_frame_alloc();
            int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB32, outW, outH, 1);
            uint8_t* buffer = (uint8_t*)av_malloc(numBytes);
            av_image_fill_arrays(rgbFrame->data, rgbFrame->linesize, buffer, AV_PIX_FMT_RGB32, outW, outH, 1);

            sws_scale(m_swsCtx, frame->data, frame->linesize, 0, srcH, rgbFrame->data, rgbFrame->linesize);

            outImage = QImage(rgbFrame->data[0], outW, outH, QImage::Format_RGB32);
            outImage = outImage.copy(); // 深拷贝
            av_free(buffer);
            av_frame_free(&rgbFrame);
        }
    } else {
        // 硬件解码：从 GPU 转回 CPU
        AVFrame* swFrame = av_frame_alloc();
        ret = av_hwframe_transfer_data(swFrame, frame, 0);
        if (ret >= 0) {
            // 按目标画质计算输出分辨率
            int srcW = swFrame->width, srcH = swFrame->height;
            int targetH = m_targetHeight.load(std::memory_order_relaxed);
            int outW = srcW, outH = srcH;
            if (targetH > 0 && targetH < srcH) {
                outH = targetH;
                outW = srcW * targetH / srcH;
                outW &= ~1; outH &= ~1;
                if (outW < 2) outW = 2;
                if (outH < 2) outH = 2;
            }
            // 目标分辨率变化时重建 sws（同线程，安全）
            if (!m_hwSwsContext || m_swsDstW != outW || m_swsDstH != outH) {
                if (m_hwSwsContext) sws_freeContext(m_hwSwsContext);
                m_hwSwsContext = sws_getContext(
                    srcW, srcH, (AVPixelFormat)swFrame->format,
                    outW, outH, AV_PIX_FMT_RGB32,
                    SWS_BILINEAR, nullptr, nullptr, nullptr);
                m_swsDstW = outW; m_swsDstH = outH;
            }

            if (m_hwSwsContext) {
                AVFrame* rgbFrame = av_frame_alloc();
                int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB32, outW, outH, 1);
                uint8_t* buffer = (uint8_t*)av_malloc(numBytes);
                av_image_fill_arrays(rgbFrame->data, rgbFrame->linesize, buffer, AV_PIX_FMT_RGB32, outW, outH, 1);

                sws_scale(m_hwSwsContext, swFrame->data, swFrame->linesize, 0, srcH, rgbFrame->data, rgbFrame->linesize);

                outImage = QImage(rgbFrame->data[0], outW, outH, QImage::Format_RGB32);
                outImage = outImage.copy();
                av_free(buffer);
                av_frame_free(&rgbFrame);
            }
        }
        av_frame_free(&swFrame);
    }

    av_frame_free(&frame);
    return !outImage.isNull();
}

bool FFmpegDecoder::decodeAudioFrame(AVPacket* packet)
{
    if (!m_audioCodecCtx) return false;

    int ret = avcodec_send_packet(m_audioCodecCtx, packet);
    if (ret < 0) return false;

    AVFrame* frame = av_frame_alloc();
    ret = avcodec_receive_frame(m_audioCodecCtx, frame);
    if (ret < 0) {
        av_frame_free(&frame);
        return false;
    }

    if (m_swrCtx) {
        uint8_t* resampledData = nullptr;
        int outSamples = av_rescale_rnd(
            swr_get_delay(m_swrCtx, frame->sample_rate) + frame->nb_samples,
            44100, frame->sample_rate, AV_ROUND_UP);

        av_samples_alloc(&resampledData, nullptr, 2, outSamples, AV_SAMPLE_FMT_S16, 0);
        int converted = swr_convert(m_swrCtx, &resampledData, outSamples,
            (const uint8_t**)frame->data, frame->nb_samples);

        if (converted > 0) {
            int dataSize = converted * 2 * av_get_bytes_per_sample(AV_SAMPLE_FMT_S16);

            // 音频滤镜处理（atempo）
            if (m_audioFilterInitialized && m_audioFilterGraph && m_playbackRate != 1.0) {
                AVFrame* filterFrame = av_frame_alloc();
                filterFrame->sample_rate = 44100;
                filterFrame->format = AV_SAMPLE_FMT_S16;
                filterFrame->nb_samples = converted;
                av_channel_layout_default(&filterFrame->ch_layout, 2);
                av_frame_get_buffer(filterFrame, 0);
                memcpy(filterFrame->data[0], resampledData, dataSize);

                av_buffersrc_add_frame(m_audioSrcCtx, filterFrame);

                AVFrame* filteredFrame = av_frame_alloc();
                ret = av_buffersink_get_frame(m_audioSinkCtx, filteredFrame);
                if (ret >= 0) {
                    QMutexLocker locker(&m_frameMutex);
                    int chunkSize = filteredFrame->nb_samples * 2 * av_get_bytes_per_sample(AV_SAMPLE_FMT_S16);
                    m_audioBuffer.append((const char*)filteredFrame->data[0], chunkSize);
                    av_frame_unref(filteredFrame);
                }
                av_frame_free(&filteredFrame);
                av_frame_free(&filterFrame);
            } else {
                QMutexLocker locker(&m_frameMutex);
                m_audioBuffer.append((const char*)resampledData, dataSize);
            }
        }
        av_freep(&resampledData);
    }

    av_frame_free(&frame);
    return true;
}

bool FFmpegDecoder::decodeFrameAt(qint64 positionMs, QImage& outImage)
{
    if (!m_formatCtx || m_videoStreamIndex < 0) return false;

    int64_t seekTarget = positionMs * 1000;
    AVRational timeBase = m_formatCtx->streams[m_videoStreamIndex]->time_base;
    int64_t seekPts = av_rescale_q(seekTarget, AV_TIME_BASE_Q, timeBase);
    av_seek_frame(m_formatCtx, m_videoStreamIndex, seekPts, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(m_videoCodecCtx);

    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    bool found = false;

    while (av_read_frame(m_formatCtx, packet) >= 0) {
        if (packet->stream_index == m_videoStreamIndex) {
            avcodec_send_packet(m_videoCodecCtx, packet);
            if (avcodec_receive_frame(m_videoCodecCtx, frame) >= 0) {
                // 硬件解码帧数据在 GPU，必须先 av_hwframe_transfer_data 传回 CPU，
                // 否则 frame->format 是 hw 像素格式，sws_getContext 不支持会返回 null。
                // （播放路径 decodeVideoFrame 已有此分支，此处对齐。）
                AVFrame* srcFrame = frame;
                AVFrame* swFrame = nullptr;
                bool hwOk = true;
                if (m_decodeMode == Hardware) {
                    swFrame = av_frame_alloc();
                    if (av_hwframe_transfer_data(swFrame, frame, 0) >= 0) {
                        srcFrame = swFrame;
                    } else {
                        hwOk = false;
                    }
                }

                if (hwOk) {
                    AVPixelFormat srcFmt = (AVPixelFormat)srcFrame->format;
                    int srcW = srcFrame->width, srcH = srcFrame->height;
                    SwsContext* sws = sws_getContext(
                        srcW, srcH, srcFmt,
                        srcW, srcH, AV_PIX_FMT_RGB32,
                        SWS_BILINEAR, nullptr, nullptr, nullptr);

                    if (sws) {
                        AVFrame* rgbFrame = av_frame_alloc();
                        int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB32, srcW, srcH, 1);
                        uint8_t* buffer = (uint8_t*)av_malloc(numBytes);
                        av_image_fill_arrays(rgbFrame->data, rgbFrame->linesize, buffer, AV_PIX_FMT_RGB32, srcW, srcH, 1);

                        sws_scale(sws, srcFrame->data, srcFrame->linesize, 0, srcH, rgbFrame->data, rgbFrame->linesize);

                        outImage = QImage(rgbFrame->data[0], srcW, srcH, QImage::Format_RGB32);
                        outImage = outImage.copy();
                        av_free(buffer);
                        av_frame_free(&rgbFrame);
                        sws_freeContext(sws);
                        found = true;
                    }
                }
                av_frame_free(&swFrame);
                break;
            }
        }
        av_packet_unref(packet);
    }

    av_frame_free(&frame);
    av_packet_free(&packet);
    return found;
}

void FFmpegDecoder::releaseResources()
{
    if (m_audioFilterGraph) {
        avfilter_graph_free(&m_audioFilterGraph);
        m_audioSrcCtx = nullptr;
        m_audioSinkCtx = nullptr;
        m_audioFilterInitialized = false;
    }

    if (m_swrCtx) {
        swr_free(&m_swrCtx);
    }

    if (m_swsCtx) {
        sws_freeContext(m_swsCtx);
        m_swsCtx = nullptr;
    }

    if (m_hwSwsContext) {
        sws_freeContext(m_hwSwsContext);
        m_hwSwsContext = nullptr;
    }
    m_swsDstW = 0;
    m_swsDstH = 0;

    if (m_audioCodecCtx) {
        avcodec_free_context(&m_audioCodecCtx);
    }

    if (m_videoCodecCtx) {
        avcodec_free_context(&m_videoCodecCtx);
    }

    if (m_hwDeviceCtx) {
        av_buffer_unref(&m_hwDeviceCtx);
    }

    if (m_formatCtx) {
        avformat_close_input(&m_formatCtx);
    }

    m_videoStreamIndex = -1;
    m_audioStreamIndex = -1;

    {
        QMutexLocker locker(&m_frameMutex);
        m_audioBuffer.clear();
        m_currentFrame = QImage();
    }
    m_lastFramePtsMs.store(-1, std::memory_order_relaxed);
}