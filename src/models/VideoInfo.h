#ifndef VIDEOINFO_H
#define VIDEOINFO_H

#include <QString>
#include <QImage>
#include <QDateTime>

struct VideoInfo
{
    QString filePath;
    QString fileName;
    qint64 fileSize = 0;
    qint64 durationMs = 0;       // 视频时长（毫秒）
    int width = 0;               // 原始宽度
    int height = 0;              // 原始高度
    double frameRate = 0.0;      // 帧率（fps）
    QString codecName;           // 编码格式（FFmpeg codec 名）
    QDateTime lastModified;
    QImage thumbnail;            // 封面缩略图（C++ 内部使用）
    QString thumbnailUrl;        // QML Image.source 用的 image:// URL（由 image provider 提供）
    bool hasThumbnail = false;

    bool operator==(const VideoInfo& other) const {
        return filePath == other.filePath;
    }
};

#endif // VIDEOINFO_H