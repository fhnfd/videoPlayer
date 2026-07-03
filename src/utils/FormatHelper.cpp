#include "FormatHelper.h"
#include <QString>

QString FormatHelper::formatFileSize(qint64 bytes)
{
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;

    if (bytes < KB) {
        return QString("%1 B").arg(bytes);
    } else if (bytes < MB) {
        return QString("%1 KB").arg(qRound((double)bytes / KB));
    } else if (bytes < GB) {
        return QString("%1 MB").arg(QString::number((double)bytes / MB, 'f', 1));
    } else {
        return QString("%1 GB").arg(QString::number((double)bytes / GB, 'f', 1));
    }
}

QString FormatHelper::formatDuration(qint64 milliseconds)
{
    qint64 totalSeconds = milliseconds / 1000;
    qint64 hours = totalSeconds / 3600;
    qint64 minutes = (totalSeconds % 3600) / 60;
    qint64 seconds = totalSeconds % 60;

    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours, 1, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    } else {
        return QString("%1:%2")
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }
}

QString FormatHelper::formatPosition(qint64 milliseconds)
{
    return formatDuration(milliseconds);
}
