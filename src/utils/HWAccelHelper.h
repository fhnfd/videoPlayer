#ifndef HWACCELHELPER_H
#define HWACCELHELPER_H

#include <cstdint>
extern "C" {
#include <libavutil/hwcontext.h>
}

class HWAccelHelper
{
public:
    // 检测当前平台最优硬件解码方案
    // 返回 AVHWDeviceType
    static AVHWDeviceType detectBestDeviceType();

    // 检查指定硬件设备是否可用
    static bool isDeviceTypeAvailable(AVHWDeviceType type);

private:
    HWAccelHelper() = default;
};

#endif // HWACCELHELPER_H
