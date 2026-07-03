#ifndef THUMBNAILGENERATOR_H
#define THUMBNAILGENERATOR_H

#include <QObject>
#include <QImage>
#include <QHash>
#include <QThreadPool>

class FFmpegDecoder;

class ThumbnailGenerator : public QObject
{
    Q_OBJECT

public:
    explicit ThumbnailGenerator(QObject* parent = nullptr);
    ~ThumbnailGenerator();

    // 请求生成封面
    void requestCover(const QString& filePath);

    // 请求生成进度条缩略图条
    void requestStrip(const QString& filePath, qint64 durationMs);

    // 获取缓存的封面
    QImage cachedCover(const QString& filePath) const;

signals:
    void thumbnailReady(const QString& filePath, const QImage& thumbnail);
    void thumbnailStripReady(const QImage& strip);

private:
    QImage generateCover(const QString& filePath);
    QImage generateStrip(const QString& filePath, qint64 durationMs);
    QString cachePath(const QString& filePath) const;

    mutable QHash<QString, QImage> m_coverCache;
    QThreadPool m_threadPool;
};

#endif // THUMBNAILGENERATOR_H