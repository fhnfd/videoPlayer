import QtQuick
import QtQuick.Controls.Basic

Item {
    id: encodeMenu

    // 显示文本 → 解码模式字符串
    function modeOf(label) {
        return label === "硬件编码" ? "Hardware" : "Software"
    }

    Rectangle {
        width: 56; height: 28
        radius: Theme.radiusButton
        color: btnEncode.containsMouse ? Theme.surfaceHover : "transparent"

        Label {
            anchors.centerIn: parent
            text: playerCore.decodeMode === "Hardware" ? "硬件" : "软件"
            color: Theme.textPrimary
            font.pixelSize: Theme.fontSizeControl
        }

        MouseArea {
            id: btnEncode
            anchors.fill: parent
            hoverEnabled: true
            onClicked: encodePopup.visible ? encodePopup.close() : encodePopup.open()
        }

        Popup {
            id: encodePopup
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
                    model: ["硬件编码", "软件编码"]

                    delegate: Rectangle {
                        width: 92
                        height: 28
                        radius: 4
                        color: {
                            if (playerCore.decodeMode === encodeMenu.modeOf(modelData)) return Theme.highlight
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
                                playerCore.setDecodeMode(encodeMenu.modeOf(modelData))
                                encodePopup.close()
                            }
                        }

                        // 硬件选项在硬件解码不可用（尝试失败）时禁用；软件选项始终可用
                        function isEnabled() {
                            return modelData !== "硬件编码" || playerCore.hwDecodeAvailable
                        }
                    }
                }
            }
        }
    }
}
