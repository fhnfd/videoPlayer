import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window

Item {
    id: searchBar
    height: 32

    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusButton
        color: Theme.background
        border.color: Theme.divider

        Row {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 4
            spacing: 4

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: "\uD83D\uDD0D"
                color: Theme.textSecondary
                font.pixelSize: 14
            }

            TextInput {
                id: searchInput
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 74
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeControl
                clip: true
                verticalAlignment: Text.AlignVCenter
                activeFocusOnPress: true

                Text {
                    anchors.fill: parent
                    text: "Search videos..."
                    color: Theme.textDisabled
                    font.pixelSize: Theme.fontSizeControl
                    visible: searchInput.text === "" && !searchInput.activeFocus
                    verticalAlignment: Text.AlignVCenter
                }

                function doSearch() {
                    playerCore.search(text)
                    if (Window.window) Window.window.releaseFocus()
                }

                Keys.onReturnPressed: doSearch()
                Keys.onEnterPressed: doSearch()
                Keys.onEscapePressed: if (Window.window) Window.window.releaseFocus()
            }

            // 搜索按钮
            Rectangle {
                width: 20; height: 20
                anchors.verticalCenter: parent.verticalCenter
                radius: 4
                color: searchBtnMa.containsMouse ? Theme.surfaceHover : "transparent"

                Label {
                    anchors.centerIn: parent
                    text: "\u25B6"
                    color: Theme.textSecondary
                    font.pixelSize: 10
                }

                MouseArea {
                    id: searchBtnMa
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        playerCore.search(searchInput.text)
                        if (Window.window) Window.window.releaseFocus()
                    }
                }
            }

            // 清空按钮
            Rectangle {
                width: 20; height: 20
                anchors.verticalCenter: parent.verticalCenter
                radius: 10
                color: clearBtnMa.containsMouse ? Theme.surfaceHover : "transparent"
                visible: searchInput.text !== ""

                Image {
                    anchors.centerIn: parent
                    width: 12; height: 12
                    source: "qrc:/qt/qml/videoPlayer/resources/icons/search_clear.svg"
                }

                MouseArea {
                    id: clearBtnMa
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: searchInput.text = ""
                }
            }
        }
    }
}