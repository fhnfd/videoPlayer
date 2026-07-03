#include "ThumbnailGenerator.h"
#include "FFmpegDecoder.h"
#include "utils/FFmpegLog.h"
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QPainter>
#include <QtConcurrent/QtConcurrent>

ThumbnailGenerator::ThumbnailGenerator(QObject* parent)
    : QObject(parent)
{
    m_threadPool.setMaxThreadCount(4);
}

ThumbnailGenerator::~ThumbnailGenerator()
{
    m_threadPool.clear();
    m_threadPool.waitForDone();
}

void ThumbnailGenerator::requestCover(const QString& filePath)
{
    // 检查缓存
    if (m_coverCache.contains(filePath)) {
        emit thumbnailReady(filePath, m_coverCache[filePath]);
        return;
    }

    // 检查磁盘缓存
    QString cachedFile = cachePath(filePath);
    if (QFileInfo::exists(cachedFile)) {
        QImage img(cachedFile);
        if (!img.isNull()) {
            m_coverCache[filePath] = img;
            emit thumbnailReady(filePath, img);
            return;
        }
    }

    // 异步生成
    QtConcurrent::run(&m_threadPool, [this, filePath, cachedFile]() {
        QImage cover = generateCover(filePath);
        if (!cover.isNull()) {
            m_coverCache[filePath] = cover;
            cover.save(cachedFile, "PNG");
            emit thumbnailReady(filePath, cover);
        }
    });
}

void ThumbnailGenerator::requestStrip(const QString& filePath, qint64 durationMs)
{
    QtConcurrent::run(&m_threadPool, [this, filePath, durationMs]() {
        QImage strip = generateStrip(filePath, durationMs);
        if (!strip.isNull()) {
            emit thumbnailStripReady(strip);
        }
    });
}

QImage ThumbnailGenerator::cachedCover(const QString& filePath) const
{
    return m_coverCache.value(filePath);
}

QImage ThumbnailGenerator::generateCover(const QString& filePath)
{
    FFmpegDecoder decoder;
    if (!decoder.open(filePath)) {
        return QImage();
    }

    qint64 durationMs = decoder.duration();
    qint64 captureMs = qMin(5000LL, durationMs / 2); // 5秒 或 中间帧

    QImage img;
    if (!decoder.decodeFrameAt(captureMs, img)) {
        // 失败则尝试 1 秒
        decoder.decodeFrameAt(1000, img);
    }

    // 缩放到 160x90
    if (!img.isNull()) {
        img = img.scaled(160, 90, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    decoder.close();
    return img;
}

QImage ThumbnailGenerator::generateStrip(const QString& filePath, qint64 durationMs)
{
    if (durationMs <= 0) return QImage();

    FFmpegDecoder decoder;
    if (!decoder.open(filePath)) {
        return QImage();
    }

    const int interval = 10000; // 10 秒
    const int thumbWidth = 160;
    const int thumbHeight = 90;
    int count = qMax(1, (int)(durationMs / interval));

    // 画布固定 160*count：解码失败的位置留黑，保证 QML 按 count 算切片索引与像素位置一一对应。
    QImage strip(thumbWidth * count, thumbHeight, QImage::Format_RGB32);
    strip.fill(Qt::black);
    QPainter painter(&strip);
    int drawn = 0;
    for (int i = 0; i < count; ++i) {
        qint64 pos = (qint64)((double)i / count * durationMs);
        QImage img;
        bool ok = decoder.decodeFrameAt(pos, img);
        if (ok) {
            img = img.scaled(thumbWidth, thumbHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            painter.drawImage(i * thumbWidth, 0, img);
            drawn++;
        }
    }
    painter.end();
    decoder.close();

    if (drawn == 0) return QImage();
    return strip;
}

QString ThumbnailGenerator::cachePath(const QString& filePath) const
{
    QByteArray hash = QCryptographicHash::hash(filePath.toUtf8(), QCryptographicHash::Md5).toHex();
    QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/thumbnails";
    QDir().mkpath(cacheDir);
    return cacheDir + "/" + hash + ".png";
}