import QtQuick
import QtQuick.Controls.Basic

Item {
    id: volumeSlider
    property real value: playerCore.volume
    property bool isDragging: false

    Row {
        anchors.fill: parent
        spacing: 4

        // 音量图标
        Rectangle {
            width: 28; height: 28
            anchors.verticalCenter: parent.verticalCenter
            color: volIcon.containsMouse ? Theme.surfaceHover : "transparent"
            radius: Theme.radiusButton

            Image {
                anchors.centerIn: parent
                width: 18; height: 18
                source: playerCore.muted || playerCore.volume === 0
                    ? "qrc:/qt/qml/videoPlayer/resources/icons/volume_mute.svg"
                    : "qrc:/qt/qml/videoPlayer/resources/icons/volume.svg"
            }

            MouseArea {
                id: volIcon
                anchors.fill: parent
                hoverEnabled: true
                onClicked: playerCore.toggleMute()
            }
        }

        // 音量滑块
        Item {
            width: parent.width - 32
            height: parent.height

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 4
                radius: Theme.radiusProgress
                color: Theme.progressBg

                Rectangle {
                    width: parent.width * volumeSlider.value
                    height: parent.height
                    radius: Theme.radiusProgress
                    color: Theme.progressFill
                }
            }

            Rectangle {
                width: 10; height: 10
                radius: 5
                color: Theme.primary
                x: (parent.width - width) * volumeSlider.value
                y: (parent.height - height) / 2
            }

            MouseArea {
                anchors.fill: parent
                onClicked: function(mouse) {
                    var val = mouse.x / parent.width
                    playerCore.setVolume(val)
                }
                onPositionChanged: function(mouse) {
                    if (pressed) {
                        var val = Math.max(0, Math.min(1, mouse.x / parent.width))
                        playerCore.setVolume(val)
                    }
                }
            }
        }
    }

    Connections {
        target: playerCore
        function onVolumeChanged() { volumeSlider.value = playerCore.volume }
        function onMutedChanged() { volumeSlider.value = playerCore.volume }
    }
}