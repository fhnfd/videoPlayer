#ifndef FORMATHELPER_H
#define FORMATHELPER_H

#include <QString>
#include <qglobal.h>

class FormatHelper
{
public:
    // 格式化文件大小: 自动转换为 KB/MB/GB
    static QString formatFileSize(qint64 bytes);

    // 格式化时长: HH:MM:SS (小时为0时返回 MM:SS)
    static QString formatDuration(qint64 milliseconds);

    // 格式化位置: mm:ss
    static QString formatPosition(qint64 milliseconds);

private:
    FormatHelper() = default;
};

#endif // FORMATHELPER_H
