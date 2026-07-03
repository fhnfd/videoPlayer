import QtQuick
import QtQuick.Controls.Basic

Item {
    id: qualityMenu

    Rectangle {
        width: 56; height: 28
        radius: Theme.radiusButton
        color: btnQuality.containsMouse ? Theme.surfaceHover : "transparent"

        Label {
            anchors.centerIn: parent
            text: playerCore.quality > 0 ? playerCore.quality + "P" : "自动"
            color: Theme.textPrimary
            font.pixelSize: Theme.fontSizeControl
        }

        MouseArea {
            id: btnQuality
            anchors.fill: parent
            hoverEnabled: true
            onClicked: qualityPopup.visible ? qualityPopup.close() : qualityPopup.open()
        }

        Popup {
            id: qualityPopup
            y: -height
            width: 100
            padding: 4
            background: Rectangle {
                color: Theme.surface
                radius: Theme.radiusPanel
                border.color: Theme.divider
            }

            Column {
                spacing: 2
                Repeater {
                    model: ["自动", "360P", "480P", "720P", "1080P", "2K", "4K"]

                    delegate: Rectangle {
                        width: 92
                        height: 28
                        radius: 4
                        color: {
                            var heights = [0, 360, 480, 720, 1080, 1440, 2160]
                            if (playerCore.quality === heights[index]) return Theme.highlight
                            return itemMa.containsMouse ? Theme.surfaceHover : "transparent"
                        }
                        opacity: isEnabled() ? 1.0 : 0.4

                        Label {
                            anchors.centerIn: parent
                            text: modelData
                            color: Theme.textPrimary
                            font.pixelSize: Theme.fontSizeControl
                        }

                        MouseArea {
                            id: itemMa
                            anchors.fill: parent
                            hoverEnabled: true
                            enabled: isEnabled()
                            onClicked: {
                                var qualities = {"自动": 0, "360P": 360, "480P": 480, "720P": 720, "1080P": 1080, "2K": 1440, "4K": 2160}
                                playerCore.setQuality(qualities[modelData])
                                qualityPopup.close()
                            }
                        }

                        function isEnabled() {
                            if (index === 0) return true
                            var heights = [0, 360, 480, 720, 1080, 1440, 2160]
                            return heights[index] <= playerCore.videoHeight
                        }
                    }
                }
            }
        }
    }
}