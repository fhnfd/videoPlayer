#ifndef MEDIAPLAYERCORE_H
#define MEDIAPLAYERCORE_H

#include <QObject>
#include <QList>
#include <QImage>
#include "models/VideoInfo.h"
#include "FFmpegDecoder.h"
#include "AudioOutput.h"
#include "ThumbnailImageProvider.h"

class FileScanner;
class ThumbnailGenerator;

class MediaPlayerCore : public QObject
{
    Q_OBJECT

    Q_PROPERTY(int playState READ playState NOTIFY playStateChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ isMuted WRITE setMuted NOTIFY mutedChanged)
    Q_PROPERTY(qreal rate READ rate WRITE setRate NOTIFY rateChanged)
    Q_PROPERTY(int quality READ quality WRITE setQuality NOTIFY qualityChanged)
    Q_PROPERTY(QString currentFile READ currentFile NOTIFY currentFileChanged)
    Q_PROPERTY(QString decodeMode READ decodeModeString NOTIFY decodeModeChanged)
    // 当前视频硬件解码是否可用（硬件尝试失败后为 false，QML 据此禁用"硬件编码"选项）
    Q_PROPERTY(bool hwDecodeAvailable READ isHwDecodeAvailable NOTIFY hwDecodeAvailableChanged)
    Q_PROPERTY(int currentVideoIndex READ currentVideoIndex NOTIFY currentVideoIndexChanged)
    Q_PROPERTY(QList<QString> qualityList READ qualityList CONSTANT)
    Q_PROPERTY(QList<QString> enabledQualityList READ enabledQualityList NOTIFY qualityListChanged)
    Q_PROPERTY(int videoWidth READ videoWidth NOTIFY videoInfoReady)
    Q_PROPERTY(int videoHeight READ videoHeight NOTIFY videoInfoReady)
    Q_PROPERTY(QImage thumbnailStrip READ thumbnailStrip NOTIFY thumbnailStripReady)
    Q_PROPERTY(QString stripUrl READ stripUrl NOTIFY thumbnailStripReady)

public:
    enum PlayState {
        Stopped = 0,
        Loaded,
        Playing,
        Paused
    };
    Q_ENUM(PlayState)

    enum SortMode {
        SortByName = 0,
        SortByDate,
        SortBySize
    };
    Q_ENUM(SortMode)

    explicit MediaPlayerCore(QObject* parent = nullptr);
    ~MediaPlayerCore();

    // 属性访问
    int playState() const { return (int)m_decoder->playState(); }
    qint64 position() const { return m_decoder->position(); }
    qint64 duration() const { return m_decoder->duration(); }
    qreal volume() const { return m_volume; }
    bool isMuted() const { return m_muted; }
    qreal rate() const { return m_rate; }
    int quality() const { return m_quality; }
    QString currentFile() const { return m_currentFile; }
    QString decodeModeString() const;
    bool isHwDecodeAvailable() const { return m_decoder->hwDecodeAvailable(); }
    int currentVideoIndex() const { return m_currentVideoIndex; }
    QList<QString> qualityList() const;
    QList<QString> enabledQualityList() const { return m_enabledQualityList; }
    int videoWidth() const { return m_decoder->videoWidth(); }
    int videoHeight() const { return m_decoder->videoHeight(); }
    QImage thumbnailStrip() const { return m_thumbnailStrip; }
    // QML Image.source 用的 URL（image://thumbnail/strip_<version>），strip 为空时返回空串。
    // version 递增确保切换视频后 QML 重新加载新 strip。
    QString stripUrl() const { return m_thumbnailStrip.isNull() ? QString() : QString("image://thumbnail/strip_%1").arg(m_stripVersion); }
    // 进度条预览：返回某一切片的 image:// URL（image://thumbnail/frame_<version>_<index>）。
    // provider 侧从已缓存的 strip_<v> 长条裁剪 160x90 切片返回，避免 QML 每次拖动重新加载
    // 整张 166240x90 strip（拖动卡死的根因）。
    // 注意：此方法是 Q_INVOKABLE，不参与 QML 绑定自动追踪；ProgressBar.qml 须在 source 绑定中
    // 同时引用 playerCore.stripUrl（NOTIFY thumbnailStripReady）才能在 strip 就绪/切换时刷新。
    Q_INVOKABLE QString stripFrameUrl(int index) const {
        return m_thumbnailStrip.isNull() ? QString() : QString("image://thumbnail/frame_%1_%2").arg(m_stripVersion).arg(index);
    }
    // 供 main.cpp 注册到 QML engine
    ThumbnailImageProvider* imageProvider() const { return m_imageProvider; }

    // 播放控制
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void togglePlayPause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void seek(qint64 positionMs);
    Q_INVOKABLE void seekRelative(qint64 deltaMs);
    Q_INVOKABLE void setVolume(qreal vol);
    Q_INVOKABLE void setMuted(bool muted);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void setRate(qreal rate);
    Q_INVOKABLE void setQuality(int quality);
    // 切换解码模式（"Hardware"/"Software"）：重新加载当前视频并保持播放位置
    Q_INVOKABLE void setDecodeMode(const QString& mode);
    Q_INVOKABLE void playVideo(int index);
    Q_INVOKABLE void nextVideo();
    Q_INVOKABLE void previousVideo();

    // 文件操作
    Q_INVOKABLE void openFolder(const QString& folderPath);
    Q_INVOKABLE void search(const QString& keyword);

    // 获取当前帧（用于渲染）
    Q_INVOKABLE QImage currentFrame() const;

    // 视频列表
    QList<VideoInfo> videoList() const { return m_filteredVideoList; }
    void setVideoList(const QList<VideoInfo>& list);

    // 排序模式
    SortMode sortMode() const { return m_sortMode; }
    void setSortMode(SortMode mode);

signals:
    void playStateChanged();
    void positionChanged();
    void durationChanged();
    void volumeChanged();
    void mutedChanged();
    void rateChanged();
    void qualityChanged();
    void currentFileChanged();
    void decodeModeChanged();
    void hwDecodeAvailableChanged();
    void currentVideoIndexChanged();
    void qualityListChanged();
    void videoInfoReady();
    void thumbnailStripReady();
    void videoListChanged();
    void frameReady();
    void audioReady();
    void playbackFinished();
    void errorOccurred(const QString& error);

private slots:
    void onDecoderFrameReady();
    void onDecoderAudioReady();
    void onDecoderPlaybackFinished();
    void onDecoderError(const QString& error);

private:
    void loadVideo(const QString& filePath);
    // 切换解码模式：保持当前播放位置重新加载视频（不重新生成缩略图条）
    void switchDecodeMode(FFmpegDecoder::DecodeMode mode);
    void updateEnabledQualityList();
    void requestThumbnailStrip();
    // 根据 m_currentPlayingPath 在 m_filteredVideoList 中重新计算 m_currentVideoIndex
    void updateCurrentVideoIndex();

    FFmpegDecoder* m_decoder;
    AudioOutput* m_audioOutput;
    FileScanner* m_fileScanner;
    ThumbnailGenerator* m_thumbnailGenerator;
    ThumbnailImageProvider* m_imageProvider;

    QList<VideoInfo> m_videoList;
    QList<VideoInfo> m_filteredVideoList;
    int m_currentVideoIndex = -1;
    QString m_currentFile;
    QString m_currentPlayingPath; // 当前实际播放视频的完整路径，独立于过滤/排序后的索引
    QString m_currentFolder;

    qreal m_volume = 1.0;
    bool m_muted = false;
    qreal m_rate = 1.0;
    int m_quality = 0; // 0 表示原始分辨率
    QList<QString> m_enabledQualityList;
    QImage m_thumbnailStrip;
    int m_stripVersion = 0; // strip URL 版本号，切换视频后递增以强制 QML 重新加载
    SortMode m_sortMode = SortByName;
    QString m_searchKeyword;
};

#endif // MEDIAPLAYERCORE_H