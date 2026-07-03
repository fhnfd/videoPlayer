import QtQuick
import QtQuick.Controls.Basic
import videoPlayer 1.0

Rectangle {
    id: videoArea
    color: "#000000"

    // 根据视频源比例计算最大显示尺寸
    property real videoAspect: playerCore.videoHeight > 0
        ? playerCore.videoWidth / playerCore.videoHeight : 16.0 / 9.0

    // 在可用空间内按比例缩放，取宽高方向中更受限的
    property real displayWidth:  videoAspect > width / Math.max(height, 1)
        ? width : height * videoAspect
    property real displayHeight: videoAspect > width / Math.max(height, 1)
        ? width / videoAspect : height

    VideoRenderer {
        id: videoRenderer
        width: videoArea.displayWidth
        height: videoArea.displayHeight
        anchors.centerIn: parent

        Connections {
            target: playerCore
            function onFrameReady() {
                videoRenderer.frame = playerCore.currentFrame()
            }
        }
    }

    // 无视频时的提示
    Rectangle {
        anchors.centerIn: parent
        width: 200
        height: 100
        color: "transparent"
        visible: playerCore.playState === 0

        Column {
            anchors.centerIn: parent
            spacing: 12

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "No Media"
                color: Theme.textSecondary
                font.pixelSize: 18
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Open a folder to start playing"
                color: Theme.textDisabled
                font.pixelSize: Theme.fontSizeSecondary
            }
        }
    }

    // 点击切换播放/暂停
    MouseArea {
        anchors.fill: parent
        onClicked: playerCore.togglePlayPause()
        onDoubleClicked: root.toggleFullscreen()
    }
}