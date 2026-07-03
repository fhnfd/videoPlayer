import QtQuick
import QtQuick.Controls.Basic

Item {
    id: rateMenu

    Rectangle {
        width: 56; height: 28
        radius: Theme.radiusButton
        color: btnRate.containsMouse ? Theme.surfaceHover : "transparent"

        Label {
            anchors.centerIn: parent
            text: playerCore.rate.toFixed(2) + "x"
            color: Theme.textPrimary
            font.pixelSize: Theme.fontSizeControl
        }

        MouseArea {
            id: btnRate
            anchors.fill: parent
            hoverEnabled: true
            onClicked: ratePopup.visible ? ratePopup.close() : ratePopup.open()
        }

        Popup {
            id: ratePopup
            y: -height
            width: 80
            padding: 4
            background: Rectangle {
                color: Theme.surface
                radius: Theme.radiusPanel
                border.color: Theme.divider
            }

            Column {
                spacing: 2
                Repeater {
                    model: [0.5, 0.75, 1.0, 1.25, 1.5, 2.0]

                    delegate: Rectangle {
                        width: 72
                        height: 28
                        radius: 4
                        color: {
                            if (Math.abs(playerCore.rate - modelData) < 0.01) return Theme.highlight
                            return itemMa.containsMouse ? Theme.surfaceHover : "transparent"
                        }

                        Label {
                            anchors.centerIn: parent
                            text: modelData.toFixed(2) + "x"
                            color: Theme.textPrimary
                            font.pixelSize: Theme.fontSizeControl
                        }

                        MouseArea {
                            id: itemMa
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                playerCore.setRate(modelData)
                                ratePopup.close()
                            }
                        }
                    }
                }
            }
        }
    }
}