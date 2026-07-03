#include "MediaPlayerCore.h"
#include "core/FileScanner.h"
#include "core/ThumbnailGenerator.h"
#include "utils/FormatHelper.h"
#include <QFileInfo>
#include <QDir>
#include <QCryptographicHash>
#include <algorithm>

MediaPlayerCore::MediaPlayerCore(QObject* parent)
    : QObject(parent)
{
    m_decoder = new FFmpegDecoder(this);
    m_audioOutput = new AudioOutput(this);
    m_fileScanner = new FileScanner(this);
    m_thumbnailGenerator = new ThumbnailGenerator(this);
    m_imageProvider = new ThumbnailImageProvider();

    // 连接解码器信号
    connect(m_decoder, &FFmpegDecoder::positionChanged, this, &MediaPlayerCore::positionChanged);
    connect(m_decoder, &FFmpegDecoder::durationChanged, this, &MediaPlayerCore::durationChanged);
    connect(m_decoder, &FFmpegDecoder::playStateChanged, this, &MediaPlayerCore::playStateChanged);
    connect(m_decoder, &FFmpegDecoder::decodeModeChanged, this, &MediaPlayerCore::decodeModeChanged);
    // 用显式 slot（lambda）转发跨对象信号，比 signal-to-signal 更可靠
    connect(m_decoder, &FFmpegDecoder::hwDecodeAvailableChanged, this, [this](bool){ emit hwDecodeAvailableChanged(); });
    connect(m_decoder, &FFmpegDecoder::frameReady, this, &MediaPlayerCore::onDecoderFrameReady);
    connect(m_decoder, &FFmpegDecoder::audioReady, this, &MediaPlayerCore::onDecoderAudioReady);
    connect(m_decoder, &FFmpegDecoder::playbackFinished, this, &MediaPlayerCore::onDecoderPlaybackFinished);
    connect(m_decoder, &FFmpegDecoder::errorOccurred, this, &MediaPlayerCore::onDecoderError);

    // 连接文件扫描器
    connect(m_fileScanner, &FileScanner::scanFinished, this, [this](const QList<VideoInfo>& list) {
        setVideoList(list);
        if (!list.isEmpty()) {
            playVideo(0);
        }
    });

    // 连接缩略图生成器
    connect(m_thumbnailGenerator, &ThumbnailGenerator::thumbnailReady, this, [this](const QString& path, const QImage& img) {
        // R3: 通过 image provider 暴露 QImage，key = md5(filePath)
        QString key = QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Md5).toHex();
        m_imageProvider->setImage(key, img);
        QString url = QString("image://thumbnail/%1").arg(key);
        // R2 修复：videoList() 返回 m_filteredVideoList，必须同时更新两份列表，
        // 否则 PlaylistModel 永远拿不到 thumbnail（pre-fix 根因）。
        bool changed = false;
        for (auto& info : m_videoList) {
            if (info.filePath == path) {
                info.thumbnail = img;
                info.thumbnailUrl = url;
                info.hasThumbnail = true;
                changed = true;
                break;
            }
        }
        for (auto& info : m_filteredVideoList) {
            if (info.filePath == path) {
                info.thumbnail = img;
                info.thumbnailUrl = url;
                info.hasThumbnail = true;
                break;
            }
        }
        if (changed) emit videoListChanged();
    });

    connect(m_thumbnailGenerator, &ThumbnailGenerator::thumbnailStripReady, this, [this](const QImage& strip) {
        // R3+R4: 用递增 version 作 key，确保切换视频后 QML Image 重新加载新 strip
        m_stripVersion++;
        QString key = QString("strip_%1").arg(m_stripVersion);
        m_imageProvider->setImage(key, strip);
        m_thumbnailStrip = strip;
        emit thumbnailStripReady();
    });
}

MediaPlayerCore::~MediaPlayerCore()
{
    m_decoder->stop();
}

QString MediaPlayerCore::decodeModeString() const
{
    return m_decoder->decodeMode() == FFmpegDecoder::Hardware ? "Hardware" : "Software";
}

QList<QString> MediaPlayerCore::qualityList() const
{
    return {"360P", "480P", "720P", "1080P", "2K", "4K"};
}

void MediaPlayerCore::updateEnabledQualityList()
{
    m_enabledQualityList.clear();
    int originalHeight = m_decoder->videoHeight();
    QList<QPair<int, QString>> allQualities = {
        {360, "360P"}, {480, "480P"}, {720, "720P"},
        {1080, "1080P"}, {1440, "2K"}, {2160, "4K"}
    };

    for (const auto& q : allQualities) {
        if (q.first <= originalHeight) {
            m_enabledQualityList.append(q.second);
        }
    }
    emit qualityListChanged();
}

void MediaPlayerCore::play()
{
    m_decoder->play();
    m_audioOutput->start();
}

void MediaPlayerCore::pause()
{
    m_decoder->pause();
    m_audioOutput->stop();
}

void MediaPlayerCore::togglePlayPause()
{
    if (m_decoder->playState() == FFmpegDecoder::Playing) {
        pause();
    } else {
        play();
    }
}

void MediaPlayerCore::stop()
{
    m_decoder->stop();
    m_audioOutput->stop();
}

void MediaPlayerCore::seek(qint64 positionMs)
{
    m_decoder->seek(positionMs);
}

void MediaPlayerCore::seekRelative(qint64 deltaMs)
{
    qint64 newPos = m_decoder->position() + deltaMs;
    newPos = qBound(0LL, newPos, m_decoder->duration());
    m_decoder->seek(newPos);
}

void MediaPlayerCore::setVolume(qreal vol)
{
    m_volume = qBound(0.0, vol, 1.0);
    m_audioOutput->setVolume(m_volume);
    emit volumeChanged();
}

void MediaPlayerCore::setMuted(bool muted)
{
    m_muted = muted;
    m_audioOutput->setMuted(m_muted);
    emit mutedChanged();
}

void MediaPlayerCore::toggleMute()
{
    setMuted(!m_muted);
}

void MediaPlayerCore::setRate(qreal rate)
{
    m_rate = rate;
    m_decoder->setRate(rate);
    emit rateChanged();
}

void MediaPlayerCore::setQuality(int quality)
{
    m_quality = quality;
    m_decoder->setQuality(quality);   // 将目标高度下推到解码管线（sws 降采样）
    emit qualityChanged();
}

void MediaPlayerCore::setDecodeMode(const QString& mode)
{
    if (mode == "Hardware") {
        switchDecodeMode(FFmpegDecoder::Hardware);
    } else if (mode == "Software") {
        switchDecodeMode(FFmpegDecoder::Software);
    }
}

void MediaPlayerCore::switchDecodeMode(FFmpegDecoder::DecodeMode mode)
{
    if (m_currentPlayingPath.isEmpty()) return;
    // 已处于目标模式则无需重载（仅同步期望值，保证下次 open 一致）
    if (m_decoder->decodeMode() == mode) {
        m_decoder->setPreferredDecodeMode(mode);
        return;
    }

    qint64 savedPos = m_decoder->position();

    m_decoder->stop();
    m_audioOutput->stop();
    m_decoder->setPreferredDecodeMode(mode);

    if (m_decoder->open(m_currentPlayingPath)) {
        updateEnabledQualityList();
        emit videoInfoReady();
        play();
        // 恢复播放位置（decode 线程启动后处理 seek 请求）
        if (savedPos > 0) {
            m_decoder->seek(savedPos);
        }
    } else {
        emit errorOccurred(QString("Failed to reload video: %1").arg(m_currentPlayingPath));
    }
}

void MediaPlayerCore::playVideo(int index)
{
    if (index < 0 || index >= m_filteredVideoList.size()) return;

    m_decoder->stop();
    m_audioOutput->stop();
    // 每个新视频默认从硬件解码开始尝试（用户手动切换的软件偏好不跨视频延续），
    // 这样不同编码格式的视频都能各自尝试硬件解码并在失败时自动回退。
    m_decoder->setPreferredDecodeMode(FFmpegDecoder::Hardware);
    m_currentVideoIndex = index;
    m_currentFile = m_filteredVideoList[index].fileName;
    m_currentPlayingPath = m_filteredVideoList[index].filePath;

    loadVideo(m_filteredVideoList[index].filePath);
    emit currentVideoIndexChanged();
    emit currentFileChanged();
}

void MediaPlayerCore::nextVideo()
{
    if (m_filteredVideoList.isEmpty()) return;
    int nextIndex = (m_currentVideoIndex + 1) % m_filteredVideoList.size();
    playVideo(nextIndex);
}

void MediaPlayerCore::previousVideo()
{
    if (m_filteredVideoList.isEmpty()) return;
    int prevIndex = (m_currentVideoIndex - 1 + m_filteredVideoList.size()) % m_filteredVideoList.size();
    playVideo(prevIndex);
}

void MediaPlayerCore::openFolder(const QString& folderPath)
{
    // 用户要求：切换文件夹时先关闭当前视频的播放。
    // 修复前：openFolder 直接 scanFolder，未停止当前播放，存在解码线程与新文件
    // 并发访问 FFmpeg 上下文的竞态（releaseResources 与 decodeLoop 竞争），
    // 表现为切换后无声音或偶发崩溃。
    stop();
    m_currentFolder = folderPath;
    m_fileScanner->scanFolder(folderPath);
}

void MediaPlayerCore::search(const QString& keyword)
{
    m_searchKeyword = keyword;
    QList<VideoInfo> filtered;
    for (const auto& info : m_videoList) {
        if (keyword.isEmpty() || info.fileName.contains(keyword, Qt::CaseInsensitive)) {
            filtered.append(info);
        }
    }
    m_filteredVideoList = filtered;
    updateCurrentVideoIndex();
    emit videoListChanged();
}

void MediaPlayerCore::setVideoList(const QList<VideoInfo>& list)
{
    m_videoList = list;
    m_filteredVideoList = list;
    updateCurrentVideoIndex();
    emit videoListChanged();

    // 异步生成封面
    for (const auto& info : list) {
        m_thumbnailGenerator->requestCover(info.filePath);
    }
}

void MediaPlayerCore::updateCurrentVideoIndex()
{
    // m_currentVideoIndex 只是 m_currentPlayingPath 在当前 m_filteredVideoList 中的位置投影，
    // 真正"正在播放"的视频由 m_currentPlayingPath 记录，不会因过滤/排序而丢失。
    m_currentVideoIndex = -1;
    if (m_currentPlayingPath.isEmpty())
        return;
    for (int i = 0; i < m_filteredVideoList.size(); ++i) {
        if (m_filteredVideoList[i].filePath == m_currentPlayingPath) {
            m_currentVideoIndex = i;
            break;
        }
    }
}

void MediaPlayerCore::setSortMode(SortMode mode)
{
    m_sortMode = mode;
    auto list = m_videoList;
    switch (mode) {
    case SortByName:
        std::sort(list.begin(), list.end(), [](const VideoInfo& a, const VideoInfo& b) {
            return a.fileName.toLower() < b.fileName.toLower();
        });
        break;
    case SortByDate:
        std::sort(list.begin(), list.end(), [](const VideoInfo& a, const VideoInfo& b) {
            return a.lastModified > b.lastModified;
        });
        break;
    case SortBySize:
        std::sort(list.begin(), list.end(), [](const VideoInfo& a, const VideoInfo& b) {
            return a.fileSize > b.fileSize;
        });
        break;
    }
    setVideoList(list);
}

QImage MediaPlayerCore::currentFrame() const
{
    return m_decoder->currentFrame();
}

void MediaPlayerCore::loadVideo(const QString& filePath)
{
    if (m_decoder->open(filePath)) {
        updateEnabledQualityList();
        emit videoInfoReady();
        requestThumbnailStrip();
        play();
    } else {
        emit errorOccurred(QString("Failed to load: %1").arg(filePath));
    }
}

void MediaPlayerCore::requestThumbnailStrip()
{
    if (!m_currentFile.isEmpty()) {
        m_thumbnailGenerator->requestStrip(m_videoList.value(m_currentVideoIndex).filePath, m_decoder->duration());
    }
}

void MediaPlayerCore::onDecoderFrameReady()
{
    emit frameReady();
}

void MediaPlayerCore::onDecoderAudioReady()
{
    emit audioReady();
    QByteArray audio = m_decoder->audioData();
    if (!audio.isEmpty()) {
        m_audioOutput->writeData(audio);
    }
}

void MediaPlayerCore::onDecoderPlaybackFinished()
{
    m_audioOutput->stop();
    emit playbackFinished();
    // 自动播放下一个
    nextVideo();
}

void MediaPlayerCore::onDecoderError(const QString& error)
{
    emit errorOccurred(error);
}