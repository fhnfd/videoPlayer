import QtQuick
import QtQuick.Controls.Basic

Item {
    id: progressBar
    // dragValue 仅在拖动时使用，避免直接赋值 progress 破坏播放位置绑定
    property real dragValue: 0
    property real progress: isDragging ? dragValue
        : (playerCore.duration > 0 ? playerCore.position / playerCore.duration : 0)
    property bool isDragging: false

    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 4
        radius: Theme.radiusProgress
        color: Theme.progressBg

        // 已播放进度
        Rectangle {
            width: parent.width * progressBar.progress
            height: parent.height
            radius: Theme.radiusProgress
            color: Theme.progressFill
        }
    }

    // 拖动滑块
    Rectangle {
        id: sliderKnob
        width: 12; height: 12
        radius: 6
        color: progressBar.isDragging ? Theme.primaryHover : Theme.primary
        x: (parent.width - width) * progressBar.progress
        y: (parent.height - height) / 2
        visible: progressBar.isDragging || progressBar.progress > 0
    }

    // 缩略图预览
    Rectangle {
        id: thumbnailPreview
        width: 160; height: 90
        radius: 4
        color: Theme.surface
        border.color: Theme.divider
        visible: progressBar.isDragging
        x: Math.min(progressBar.width - width, Math.max(0, sliderKnob.x + sliderKnob.width / 2 - width / 2))
        y: -height - 8
        clip: true

        Image {
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop
            // R4 + 性能优化（拖动卡死修复）：
            // 每次拖动按 stripIdx 请求一张 160x90 切片 URL（image://thumbnail/frame_<v>_<idx>），
            // provider 侧从已缓存的 strip_<v> 长条裁剪返回，避免 QML Image 重新加载整张 166240x90 strip。
            // 引用 playerCore.stripUrl 是为了让绑定在 thumbnailStripReady 信号触发时自动刷新
            // （stripFrameUrl 是 Q_INVOKABLE，本身不参与绑定追踪）。
            source: playerCore.stripUrl !== "" ? playerCore.stripFrameUrl(stripIdx) : ""
            cache: false
            // strip 是 160*count x 90 长条（每 10 秒一切片），按拖动位置选择对应切片索引
            property int stripCount: playerCore.duration > 0 ? Math.max(1, Math.floor(playerCore.duration / 10000)) : 1
            property int stripIdx: Math.min(stripCount - 1, Math.floor(progressBar.progress * stripCount))
        }
    }

    MouseArea {
        id: progressMouseArea
        anchors.fill: parent
        hoverEnabled: true
        preventStealing: true

        onPressed: function(mouse) {
            progressBar.isDragging = true
            updateProgress(mouse.x)
        }
        onPositionChanged: function(mouse) {
            if (progressBar.isDragging) {
                // 安全网：若 pressed 为 false 说明按钮已松开但 onReleased 未触发（grab 丢失），
                // 直接 seek + 重置，避免小圆点继续跟鼠标
                if (!progressMouseArea.pressed) {
                    updateProgress(mouse.x)
                    playerCore.seek(progressBar.dragValue * playerCore.duration)
                    progressBar.isDragging = false
                    return
                }
                updateProgress(mouse.x)
            }
        }
        onReleased: function(mouse) {
            updateProgress(mouse.x)
            playerCore.seek(progressBar.progress * playerCore.duration)
            progressBar.isDragging = false
        }
        onCanceled: function(mouse) {
            // grab 被父级抢走时触发；与 onReleased 同样处理（seek + 重置），
            // 避免松开后小圆点继续跟着鼠标。
            playerCore.seek(progressBar.dragValue * playerCore.duration)
            progressBar.isDragging = false
        }
    }

    function updateProgress(mouseX) {
        progressBar.dragValue = Math.max(0, Math.min(1, mouseX / progressBar.width))
    }
}
