#include "ThumbnailImageProvider.h"

ThumbnailImageProvider::ThumbnailImageProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage ThumbnailImageProvider::requestImage(const QString& id, QSize* size, const QSize& requestedSize)
{
    QMutexLocker l(&m_mutex);

    // 性能优化（进度条预览卡死修复）：解析 "frame_<v>_<idx>" 格式 →
    // 从已缓存的 "strip_<v>" 长条裁剪 160x90 切片返回。
    // 这样 QML 每次拖动只请求一张 160x90 小图（provider 内存裁剪，O(1)），
    // 而非让 QML Image 重新加载整张 166240x90 strip（pre-fix 拖动卡死的根因）。
    if (id.startsWith(QLatin1String("frame_"))) {
        const QStringList parts = id.split('_');
        // 期望格式：frame_<version>_<index>
        if (parts.size() == 3) {
            const QString stripKey = "strip_" + parts[1];
            const QImage strip = m_images.value(stripKey);
            if (strip.isNull()) {
                return QImage();
            }
            bool okIdx = false;
            const int idx = parts[2].toInt(&okIdx);
            if (!okIdx || idx < 0) {
                return QImage();
            }
            const int frameW = 160;
            const int frameH = 90;
            int x = idx * frameW;
            // 越界保护：超出 strip 宽度时取最后一帧
            if (x + frameW > strip.width()) {
                x = qMax(0, strip.width() - frameW);
            }
            QImage slice = strip.copy(x, 0, frameW, frameH);
            if (size) *size = slice.size();
            return slice;
        }
    }

    QImage img = m_images.value(id);
    if (img.isNull()) {
        return QImage();
    }
    if (size) *size = img.size();
    // 仅当 QML 显式要求缩放（requestedSize 非空且有效）时缩放；否则原样返回，
    // 由 QML Image 的 fillMode 处理显示。
    if (requestedSize.isValid() && !requestedSize.isEmpty() &&
        requestedSize.width() > 0 && requestedSize.height() > 0 &&
        requestedSize != img.size()) {
        img = img.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return img;
}

void ThumbnailImageProvider::setImage(const QString& id, const QImage& img)
{
    QMutexLocker l(&m_mutex);
    m_images[id] = img;
}

bool ThumbnailImageProvider::hasImage(const QString& id) const
{
    QMutexLocker l(&m_mutex);
    return m_images.contains(id) && !m_images[id].isNull();
}
