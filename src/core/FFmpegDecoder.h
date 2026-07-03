#ifndef FFMPEGDECODER_H
#define FFMPEGDECODER_H

#include <QObject>
#include <QImage>
#include <QThread>
#include <QMutex>
#include <atomic>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
#include <libavutil/hwcontext.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavfilter/avfilter.h>
#include <libavfilter/buffersink.h>
#include <libavfilter/buffersrc.h>
}

class FFmpegDecoder : public QObject
{
    Q_OBJECT

public:
    enum DecodeMode {
        Hardware,
        Software
    };

    enum PlayState {
        Stopped,
        Loaded,
        Playing,
        Paused
    };

    explicit FFmpegDecoder(QObject* parent = nullptr);
    ~FFmpegDecoder();

    // 打开视频文件
    bool open(const QString& filePath);

    // 关闭当前文件
    void close();

    // 播放控制
    void play();
    void pause();
    void stop();

    // 跳转到指定位置（毫秒）
    void seek(qint64 positionMs);

    // 设置倍速
    void setRate(double rate);

    // 设置画质（目标高度，0 表示原始分辨率）
    void setQuality(int targetHeight);

    // 设置期望的解码模式（下次 open 时生效）。默认 Hardware。
    // open() 会尝试该模式；若期望硬件且失败，则自动回退软件并将 hwDecodeAvailable 置 false。
    void setPreferredDecodeMode(DecodeMode mode) { m_preferredDecodeMode.store(mode, std::memory_order_relaxed); }

    // 获取属性
    qint64 duration() const { return m_durationMs; }
    qint64 position() const { return m_positionMs; }
    PlayState playState() const { return m_playState; }
    DecodeMode decodeMode() const { return m_decodeMode; }
    // 当前视频的硬件解码是否可用（未尝试失败）。失败后回退软件时返回 false，
    // QML 据此禁用"硬件编码"选项。
    bool hwDecodeAvailable() const { return !m_hwDecodeFailed.load(std::memory_order_relaxed); }
    int videoWidth() const { return m_videoWidth; }
    int videoHeight() const { return m_videoHeight; }
    double frameRate() const { return m_frameRate; }

    // 获取当前帧（用于渲染）
    QImage currentFrame() const;

    // 获取当前音频数据
    QByteArray audioData() const;

    // 最近一帧解码后的 frame pts（ms）
    qint64 lastFramePtsMs() const { return m_lastFramePtsMs.load(std::memory_order_relaxed); }

    // 解码一帧（用于缩略图生成）
    bool decodeFrameAt(qint64 positionMs, QImage& outImage);

signals:
    void positionChanged(qint64 positionMs);
    void durationChanged(qint64 durationMs);
    void playStateChanged(int state);
    void decodeModeChanged(int mode);
    // 当前视频硬件解码可用性变化（open 后发出）
    void hwDecodeAvailableChanged(bool available);
    void frameReady();
    void audioReady();
    void playbackFinished();
    void errorOccurred(const QString& error);

private slots:
    void decodeLoop();

private:
    // 初始化视频解码器
    bool initVideoDecoder(int streamIndex);
    // 初始化音频解码器
    bool initAudioDecoder(int streamIndex);
    // 尝试硬件解码
    bool tryHardwareDecode(int streamIndex);
    // 回退到软件解码
    bool fallbackToSoftwareDecode(int streamIndex);
    // 释放资源
    void releaseResources();
    // 解码视频帧
    bool decodeVideoFrame(AVPacket* packet, QImage& outImage);
    // 解码音频帧
    bool decodeAudioFrame(AVPacket* packet);
    // 初始化音频滤镜（atempo）
    void initAudioFilter();
    // 时间戳转毫秒
    qint64 ptsToMs(int64_t pts, AVRational timeBase);

    // FFmpeg 资源
    AVFormatContext* m_formatCtx = nullptr;
    AVCodecContext* m_videoCodecCtx = nullptr;
    AVCodecContext* m_audioCodecCtx = nullptr;
    AVBufferRef* m_hwDeviceCtx = nullptr;
    SwsContext* m_swsCtx = nullptr;
    SwrContext* m_swrCtx = nullptr;
    AVFilterGraph* m_audioFilterGraph = nullptr;
    AVFilterContext* m_audioSrcCtx = nullptr;
    AVFilterContext* m_audioSinkCtx = nullptr;

    int m_videoStreamIndex = -1;
    int m_audioStreamIndex = -1;
    AVRational m_videoTimeBase;

    // 视频属性
    int m_videoWidth = 0;
    int m_videoHeight = 0;
    double m_frameRate = 0.0;
    qint64 m_durationMs = 0;

    // 播放状态
    std::atomic<PlayState> m_playState{Stopped};
    std::atomic<DecodeMode> m_decodeMode{Software};
    // 期望的解码模式（默认硬件）。仅 setPreferredDecodeMode 修改；自动回退不改它。
    std::atomic<DecodeMode> m_preferredDecodeMode{Hardware};
    // 当前视频尝试硬件解码是否失败（open 时复位；尝试失败置 true）
    std::atomic<bool> m_hwDecodeFailed{false};
    std::atomic<qint64> m_positionMs{0};
    std::atomic<bool> m_seekRequested{false};
    std::atomic<qint64> m_seekTarget{0};
    std::atomic<double> m_playbackRate{1.0};
    std::atomic<bool> m_running{false};

    // 画质目标高度（0=原始）；解码线程据此在 sws 阶段降采样
    std::atomic<int> m_targetHeight{0};
    // 当前 sws 目标分辨率（解码线程读写，用于检测是否需重建 sws）
    int m_swsDstW = 0;
    int m_swsDstH = 0;

    // 帧缓存
    mutable QMutex m_frameMutex;
    QImage m_currentFrame;
    mutable QByteArray m_audioBuffer;

    // 最近一帧解码后的 frame pts（ms），用于位置更新
    std::atomic<qint64> m_lastFramePtsMs{-1};

    // 硬件解码 RGB 转换上下文（复用，避免每帧重建）
    SwsContext* m_hwSwsContext = nullptr;

    QThread* m_decodeThread = nullptr;
    bool m_audioFilterInitialized = false;
};

#endif // FFMPEGDECODER_H