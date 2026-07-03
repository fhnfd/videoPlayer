import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

Rectangle {
    id: titleBar
    width: parent.width
    height: Theme.titleBarHeight
    color: Theme.background
    z: 10

    property string windowTitle: "Video Player"

    MouseArea {
        id: dragArea
        anchors.fill: parent
        property point lastPos: Qt.point(0, 0)
        onPressed: function(mouse) {
            lastPos = Qt.point(mouse.x, mouse.y)
        }
        onPositionChanged: function(mouse) {
            if (pressed) {
                var dx = mouse.x - lastPos.x
                var dy = mouse.y - lastPos.y
                root.x += dx
                root.y += dy
            }
        }
        onDoubleClicked: {
            if (root.isMaximized) {
                root.visibility = Window.Windowed
                root.isMaximized = false
            } else {
                root.visibility = Window.Maximized
                root.isMaximized = true
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // 标题
        Label {
            text: titleBar.windowTitle
            color: Theme.textSecondary
            font.pixelSize: Theme.fontSizeTitle
            leftPadding: 12
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
        }

        // 最小化按钮
        Rectangle {
            width: 46
            height: Theme.titleBarHeight
            color: maMinimize.containsMouse ? Theme.surfaceHover : "transparent"

            Image {
                anchors.centerIn: parent
                width: 16; height: 16
                source: "qrc:/qt/qml/videoPlayer/resources/icons/minimize.svg"
            }

            MouseArea {
                id: maMinimize
                anchors.fill: parent
                hoverEnabled: true
                onClicked: root.hide()
            }
        }

        // 最大化/还原按钮
        Rectangle {
            width: 46
            height: Theme.titleBarHeight
            color: maMaximize.containsMouse ? Theme.surfaceHover : "transparent"

            Image {
                anchors.centerIn: parent
                width: 16; height: 16
                source: root.isMaximized
                    ? "qrc:/qt/qml/videoPlayer/resources/icons/restore.svg"
                    : "qrc:/qt/qml/videoPlayer/resources/icons/maximize.svg"
            }

            MouseArea {
                id: maMaximize
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    if (root.isMaximized) {
                        root.visibility = Window.Windowed
                        root.isMaximized = false
                    } else {
                        root.visibility = Window.Maximized
                        root.isMaximized = true
                    }
                }
            }
        }

        // 关闭按钮
        Rectangle {
            width: 46
            height: Theme.titleBarHeight
            color: maClose.containsMouse ? Theme.error : "transparent"

            Image {
                anchors.centerIn: parent
                width: 16; height: 16
                source: "qrc:/qt/qml/videoPlayer/resources/icons/close.svg"
            }

            MouseArea {
                id: maClose
                anchors.fill: parent
                hoverEnabled: true
                onClicked: Qt.quit()
            }
        }
    }
}