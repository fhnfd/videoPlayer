#ifndef FILESCANNER_H
#define FILESCANNER_H

#include <QObject>
#include <QList>
#include "models/VideoInfo.h"

class FileScanner : public QObject
{
    Q_OBJECT

public:
    explicit FileScanner(QObject* parent = nullptr);

    // 扫描文件夹
    void scanFolder(const QString& folderPath);

    // 支持的视频扩展名
    static QStringList supportedExtensions();

signals:
    void scanFinished(const QList<VideoInfo>& videoList);
    void scanError(const QString& error);

private:
    void scanRecursive(const QString& dirPath, QList<VideoInfo>& result);
    VideoInfo extractVideoInfo(const QString& filePath);
};

#endif // FILESCANNER_H