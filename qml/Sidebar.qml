import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import QtQuick.Dialogs

Rectangle {
    id: sidebar
    color: Theme.surface
    clip: true

    property string currentFolderPath: ""

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        // 打开文件夹按钮 + 路径
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Rectangle {
                width: 36; height: 36
                radius: Theme.radiusButton
                color: btnFolder.containsMouse ? Theme.primaryHover : Theme.primary

                Image {
                    anchors.centerIn: parent
                    width: 20; height: 20
                    source: "qrc:/qt/qml/videoPlayer/resources/icons/folder.svg"
                }

                MouseArea {
                    id: btnFolder
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: folderDialog.open()
                }
            }

            Label {
                text: sidebar.currentFolderPath
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSecondary
                elide: Text.ElideMiddle
                Layout.fillWidth: true
            }
        }

        // 搜索栏
        SearchBar {
            Layout.fillWidth: true
        }

        // 视频列表
        PlaylistView {
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }

    // 文件夹选择对话框
    FolderDialog {
        id: folderDialog
        onAccepted: {
            sidebar.currentFolderPath = selectedFolder.toString().replace("file:///", "")
            playerCore.openFolder(sidebar.currentFolderPath)
        }
    }
}