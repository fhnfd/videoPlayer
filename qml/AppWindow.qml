import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

ApplicationWindow {
    id: root
    visible: true
    width: 1280
    height: 720
    minimumWidth: 800
    minimumHeight: 500
    title: "Video Player"
    color: Theme.background
    flags: Qt.Window | Qt.FramelessWindowHint

    property bool isFullscreen: false
    property bool isMaximized: false
    property bool controlsVisible: true

    onVisibilityChanged: {
        root.isMaximized = (root.visibility === Window.Maximized)
    }

    // 控件自动隐藏计时器
    // 拖动进度条时暂停（防止 ControlBar 隐藏 → ProgressBar 不可见 → grab 丢失 → 松开不触发 onReleased）
    Timer {
        id: hideTimer
        interval: 3000
        running: root.controlsVisible && !controlBar.containsMouse && !controlBar.isDragging
        onTriggered: root.controlsVisible = false
    }

    function showControls() {
        root.controlsVisible = true
        hideTimer.restart()
    }

    // 将焦点交还键盘处理器，使搜索输入框失焦、播放快捷键重新生效
    function releaseFocus() {
        keyHandler.forceActiveFocus()
    }

    function toggleFullscreen() {
        if (root.isFullscreen) {
            root.visibility = Window.Windowed
            root.isFullscreen = false
        } else {
            root.visibility = Window.FullScreen
            root.isFullscreen = true
        }
    }

    // 播放器错误处理
    Connections {
        target: playerCore
        function onErrorOccurred(error) {
            console.warn("Player error:", error)
        }
    }

    // 自定义标题栏
    TitleBar {
        id: titleBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        visible: !root.isFullscreen
        z: 10
    }

    // 主体区域：视频覆盖控件栏和菜单栏
    Item {
        anchors.top: root.isFullscreen ? parent.top : titleBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        // 视频播放区域（填充到菜单栏左边界，按比例显示）
        VideoPlayerArea {
            id: videoArea
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.right: sidebar.left
        }

        // 底部控件栏（覆盖在视频上方，宽度与视频可见区域对齐）
        ControlBar {
            id: controlBar
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: sidebar.left
            visible: root.controlsVisible
            z: 10
        }

        // 右侧菜单栏（覆盖在视频右侧）
        Sidebar {
            id: sidebar
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            width: root.isFullscreen ? 0 : Theme.sidebarWidth
            visible: !root.isFullscreen
            z: 5
        }
    }

    // 鼠标/键盘交互：恢复控件显示
    // 顶层：点击时收回焦点并显示控件。hoverEnabled 关闭，避免拦截下层按钮的 hover，
    // 使按钮 containsMouse 能正常随鼠标进出更新（pressed 事件通过 mouse.accepted=false 传播给下层按钮）。
    MouseArea {
        anchors.fill: parent
        z: 100
        hoverEnabled: false
        acceptedButtons: Qt.AllButtons
        propagateComposedEvents: true
        onPressed: function(mouse) {
            keyHandler.forceActiveFocus()
            mouse.accepted = false
            root.showControls()
        }
    }

    // 底层：鼠标移动显示控件、滚轮调节音量（仅在无控件覆盖区域生效）
    MouseArea {
        anchors.fill: parent
        z: -1
        hoverEnabled: true
        acceptedButtons: Qt.NoButton
        onPositionChanged: root.showControls()
        onWheel: function(wheel) {
            if (wheel.x > root.width - (root.isFullscreen ? 0 : Theme.sidebarWidth)) {
                wheel.accepted = false
                return
            }
            var delta = wheel.angleDelta.y > 0 ? 0.05 : -0.05
            playerCore.setVolume(playerCore.volume + delta)
            root.showControls()
        }
    }

    // 键盘快捷键
    Item {
        id: keyHandler
        anchors.fill: parent
        focus: true
        Keys.onPressed: function(event) {
            root.showControls()
            switch (event.key) {
            case Qt.Key_Space:
                playerCore.togglePlayPause()
                event.accepted = true
                break
            case Qt.Key_Left:
                playerCore.seekRelative(-10000)
                event.accepted = true
                break
            case Qt.Key_Right:
                playerCore.seekRelative(10000)
                event.accepted = true
                break
            case Qt.Key_Up:
                playerCore.setVolume(playerCore.volume + 0.1)
                event.accepted = true
                break
            case Qt.Key_Down:
                playerCore.setVolume(playerCore.volume - 0.1)
                event.accepted = true
                break
            case Qt.Key_F:
                root.toggleFullscreen()
                event.accepted = true
                break
            case Qt.Key_M:
                playerCore.toggleMute()
                event.accepted = true
                break
            case Qt.Key_Escape:
                if (root.isFullscreen) {
                    root.toggleFullscreen()
                }
                event.accepted = true
                break
            }
        }
    }

    // 长按键盘支持
    Timer {
        id: keyRepeatTimer
        interval: 100
        repeat: true
        property var repeatAction: null
        onTriggered: { if (repeatAction) repeatAction() }
    }

    Timer {
        id: keyRepeatDelay
        interval: 300
        onTriggered: {
            if (keyRepeatTimer.repeatAction) keyRepeatTimer.start()
        }
    }

    function handleKeyRepeat(action) {
        action()
        keyRepeatTimer.repeatAction = action
        keyRepeatDelay.start()
    }

    function stopKeyRepeat() {
        keyRepeatTimer.stop()
        keyRepeatDelay.stop()
        keyRepeatTimer.repeatAction = null
    }
}