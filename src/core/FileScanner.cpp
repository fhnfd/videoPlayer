#include "FileScanner.h"
#include <QDirIterator>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}

FileScanner::FileScanner(QObject* parent)
    : QObject(parent)
{
}

QStringList FileScanner::supportedExtensions()
{
    return {"*.mp4", "*.mkv", "*.avi", "*.mov", "*.wmv", "*.flv", "*.webm", "*.ts", "*.m4v", "*.mpg", "*.mpeg", "*.3gp", "*.rmvb"};
}

void FileScanner::scanFolder(const QString& folderPath)
{
    QList<VideoInfo> videoList;
    scanRecursive(folderPath, videoList);

    // 默认按文件名排序
    std::sort(videoList.begin(), videoList.end(), [](const VideoInfo& a, const VideoInfo& b) {
        return a.fileName.toLower() < b.fileName.toLower();
    });

    emit scanFinished(videoList);
}

void FileScanner::scanRecursive(const QString& dirPath, QList<VideoInfo>& result)
{
    QDirIterator it(dirPath, supportedExtensions(), QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        VideoInfo info = extractVideoInfo(it.filePath());
        if (!info.fileName.isEmpty()) {
            result.append(info);
        }
    }
}

VideoInfo FileScanner::extractVideoInfo(const QString& filePath)
{
    VideoInfo info;
    QFileInfo fileInfo(filePath);

    info.filePath = filePath;
    info.fileName = fileInfo.fileName();
    info.fileSize = fileInfo.size();
    info.lastModified = fileInfo.lastModified();
    info.hasThumbnail = false;

    // 使用 FFmpeg 获取元信息
    AVFormatContext* fmtCtx = nullptr;
    if (avformat_open_input(&fmtCtx, filePath.toUtf8().constData(), nullptr, nullptr) == 0) {
        if (avformat_find_stream_info(fmtCtx, nullptr) >= 0) {
            // 时长
            if (fmtCtx->duration > 0) {
                info.durationMs = fmtCtx->duration / 1000;
            }

            // 视频流信息
            int videoIdx = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
            if (videoIdx >= 0) {
                AVStream* stream = fmtCtx->streams[videoIdx];
                info.width = stream->codecpar->width;
                info.height = stream->codecpar->height;
                // 编码格式（FFmpeg codec 名，如 h264/hevc）
                info.codecName = QString::fromUtf8(avcodec_get_name(stream->codecpar->codec_id));
                // 帧率
                if (stream->avg_frame_rate.num > 0 && stream->avg_frame_rate.den > 0) {
                    info.frameRate = av_q2d(stream->avg_frame_rate);
                }
                if (info.durationMs == 0 && stream->duration > 0) {
                    info.durationMs = stream->duration * av_q2d(stream->time_base) * 1000;
                }
            }
        }
        avformat_close_input(&fmtCtx);
    }

    return info;
}