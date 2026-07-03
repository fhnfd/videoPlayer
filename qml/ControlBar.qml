import QtQuick
import QtQuick.Layouts
// 用别名导入 Controls.Basic，避免其标准 ProgressBar 影子覆盖本地 videoPlayer.ProgressBar。
import QtQuick.Controls.Basic as Controls

Rectangle {
    id: controlBar
    height: Theme.controlBarHeight
    color: "#B0000000"
    z: 10

    property bool containsMouse: false
    // 暴露 ProgressBar 拖动状态给 AppWindow，防止拖动进度条时 hideTimer 隐藏 ControlBar
    // （ControlBar 隐藏会导致 ProgressBar 不可见 → MouseArea 静默丢失 grab → 松开不触发 onReleased）
    property bool isDragging: progressBar.isDragging

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onEntered: controlBar.containsMouse = true
        onExited: controlBar.containsMouse = false
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // 进度条（本地 videoPlayer.ProgressBar）
        ProgressBar {
            id: progressBar
            Layout.fillWidth: true
            Layout.preferredHeight: 12
        }

        // 控件行
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 2
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            spacing: 8

            // 播放/暂停
            Rectangle {
                width: 32; height: 32
                radius: Theme.radiusButton
                color: btnPlayPause.containsMouse ? Theme.surfaceHover : "transparent"

                Image {
                    anchors.centerIn: parent
                    width: 20; height: 20
                    source: playerCore.playState === 2
                        ? "qrc:/qt/qml/videoPlayer/resources/icons/pause.svg"
                        : "qrc:/qt/qml/videoPlayer/resources/icons/play.svg"
                }

                MouseArea {
                    id: btnPlayPause
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: playerCore.togglePlayPause()
                }
            }

            // 时间显示
            Controls.Label {
                text: formatTime(playerCore.position) + " / " + formatTime(playerCore.duration)
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeControl
                Layout.preferredWidth: 200
                horizontalAlignment: Text.AlignLeft
            }

            Item { Layout.fillWidth: true }

            // 编码选择（硬件/软件）
            EncodeMenu {
                id: encodeMenu
                Layout.preferredWidth: 56
                Layout.preferredHeight: 28
            }

            // 画质选择
            QualityMenu {
                id: qualityMenu
                Layout.preferredWidth: 56
                Layout.preferredHeight: 28
            }

            // 倍速选择
            RateMenu {
                id: rateMenu
                Layout.preferredWidth: 56
                Layout.preferredHeight: 28
            }

            // 音量控制
            VolumeSlider {
                Layout.preferredWidth: 120
                Layout.preferredHeight: 32
            }

            // 全屏按钮
            Rectangle {
                width: 32; height: 32
                radius: Theme.radiusButton
                color: btnFullscreen.containsMouse ? Theme.surfaceHover : "transparent"

                Image {
                    anchors.centerIn: parent
                    width: 20; height: 20
                    source: root.isFullscreen
                        ? "qrc:/qt/qml/videoPlayer/resources/icons/fullscreen_exit.svg"
                        : "qrc:/qt/qml/videoPlayer/resources/icons/fullscreen.svg"
                }

                MouseArea {
                    id: btnFullscreen
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.toggleFullscreen()
                }
            }
        }
    }

    function formatTime(ms) {
        var totalSec = Math.floor(ms / 1000)
        var hours = Math.floor(totalSec / 3600)
        var minutes = Math.floor((totalSec % 3600) / 60)
        var seconds = totalSec % 60
        var hh = (hours < 10 ? "0" : "") + hours
        var mm = (minutes < 10 ? "0" : "") + minutes
        var ss = (seconds < 10 ? "0" : "") + seconds
        return hh + ":" + mm + ":" + ss
    }
}