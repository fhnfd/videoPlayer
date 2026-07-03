#ifndef THUMBNAILIMAGEPROVIDER_H
#define THUMBNAILIMAGEPROVIDER_H

#include <QQuickImageProvider>
#include <QHash>
#include <QMutex>
#include <QImage>

// 把 C++ 侧生成的 QImage（封面/缩略图条）通过 image://thumbnail/<id> URL 暴露给 QML Image。
// QML Image.source 只接受 URL，无法直接消费 QImage QVariant。
class ThumbnailImageProvider : public QQuickImageProvider
{
public:
    ThumbnailImageProvider();

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;

    // 由 ThumbnailGenerator 完成时调用，存入缓存。线程安全（可能从 QtConcurrent 线程调用）。
    void setImage(const QString& id, const QImage& img);
    bool hasImage(const QString& id) const;

private:
    mutable QMutex m_mutex;
    QHash<QString, QImage> m_images;
};

#endif // THUMBNAILIMAGEPROVIDER_H
