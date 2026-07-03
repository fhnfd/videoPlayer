#ifndef FFMPEGLOG_H
#define FFMPEGLOG_H

#include <QtGlobal>
#include <QString>

class FFmpegLog
{
public:
    // 安装 FFmpeg 日志回调
    static void installCallback();

    // 自定义日志级别
    enum LogLevel {
        Debug,
        Info,
        Warning,
        Error
    };

    // 静态日志输出
    static void log(const char* message, LogLevel level = Info);
    static void log(const QString& message, LogLevel level = Info);

private:
    FFmpegLog() = default;
    static void ffmpegLogCallback(void* ptr, int level, const char* fmt, va_list vl);
};

#endif // FFMPEGLOG_H
