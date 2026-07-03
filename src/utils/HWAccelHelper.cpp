#include "HWAccelHelper.h"
extern "C" {
#include <libavutil/hwcontext.h>
}
#include "FFmpegLog.h"

AVHWDeviceType HWAccelHelper::detectBestDeviceType()
{
    // 优先级: 按平台推荐
#ifdef Q_OS_WIN
    // Windows 优先 D3D11VA，其次 DXVA2
    if (isDeviceTypeAvailable(AV_HWDEVICE_TYPE_D3D11VA)) {
        FFmpegLog::log("Hardware acceleration: using D3D11VA", FFmpegLog::Info);
        return AV_HWDEVICE_TYPE_D3D11VA;
    }
    if (isDeviceTypeAvailable(AV_HWDEVICE_TYPE_DXVA2)) {
        FFmpegLog::log("Hardware acceleration: using DXVA2", FFmpegLog::Info);
        return AV_HWDEVICE_TYPE_DXVA2;
    }
#endif

#ifdef Q_OS_LINUX
    // Linux 优先 VAAPI，其次 VDPAU
    if (isDeviceTypeAvailable(AV_HWDEVICE_TYPE_VAAPI)) {
        FFmpegLog::log("Hardware acceleration: using VAAPI", FFmpegLog::Info);
        return AV_HWDEVICE_TYPE_VAAPI;
    }
    if (isDeviceTypeAvailable(AV_HWDEVICE_TYPE_VDPAU)) {
        FFmpegLog::log("Hardware acceleration: using VDPAU", FFmpegLog::Info);
        return AV_HWDEVICE_TYPE_VDPAU;
    }
#endif

#ifdef Q_OS_MAC
    // macOS 使用 VideoToolbox
    if (isDeviceTypeAvailable(AV_HWDEVICE_TYPE_VIDEOTOOLBOX)) {
        FFmpegLog::log("Hardware acceleration: using VideoToolbox", FFmpegLog::Info);
        return AV_HWDEVICE_TYPE_VIDEOTOOLBOX;
    }
#endif

    FFmpegLog::log("No hardware acceleration available, falling back to software decoding", FFmpegLog::Warning);
    return AV_HWDEVICE_TYPE_NONE;
}

bool HWAccelHelper::isDeviceTypeAvailable(AVHWDeviceType type)
{
    AVHWDeviceType current = AV_HWDEVICE_TYPE_NONE;
    do {
        current = av_hwdevice_iterate_types(current);
        if (current == type) {
            return true;
        }
    } while (current != AV_HWDEVICE_TYPE_NONE);

    return false;
}
