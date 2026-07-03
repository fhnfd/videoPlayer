import QtQuick
import QtQuick.Controls.Basic

ListView {
    id: playlistView
    clip: true
    model: playlistModel
    spacing: 2
    ScrollBar.vertical: ScrollBar {
        policy: ScrollBar.AsNeeded
        contentItem: Rectangle {
            implicitWidth: 6
            radius: 3
            color: Theme.textDisabled
        }
    }

    // 右键视频项时展示的详情 Popup（共享，避免每项 delegate 各建一个）
    property string detailName
    property string detailDuration
    property string detailSize
    property string detailResolution
    property string detailFrameRate
    property string detailCodec

    Popup {
        id: infoPopup
        width: 240
        height: 300
        padding: 12
        modal: false
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle {
            color: Theme.surface
            radius: Theme.radiusPanel
            border.color: Theme.divider
        }

        Column {
            anchors.fill: parent
            spacing: 4

            Label {
                text: "视频名称"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSecondary
            }
            Label {
                width: parent.width
                text: playlistView.detailName
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeTitle
                wrapMode: Text.Wrap
                elide: Text.ElideRight
                maximumLineCount: 3
            }

            Item { width: 1; height: 4 } // 分组间隔

            Label {
                text: "视频时长"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSecondary
            }
            Label {
                text: playlistView.detailDuration
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeTitle
            }

            Item { width: 1; height: 4 } // 分组间隔

            Label {
                text: "视频大小"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSecondary
            }
            Label {
                text: playlistView.detailSize
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeTitle
            }

            Item { width: 1; height: 4 } // 分组间隔

            Label {
                text: "分辨率"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSecondary
            }
            Label {
                text: playlistView.detailResolution
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeTitle
            }

            Item { width: 1; height: 4 } // 分组间隔

            Label {
                text: "帧率"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSecondary
            }
            Label {
                text: playlistView.detailFrameRate
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeTitle
            }

            Item { width: 1; height: 4 } // 分组间隔

            Label {
                text: "编码格式"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSizeSecondary
            }
            Label {
                text: playlistView.detailCodec
                color: Theme.textPrimary
                font.pixelSize: Theme.fontSizeTitle
            }
        }
    }

    delegate: Rectangle {
        width: playlistView.width
        height: 56
        radius: 4
        color: isPlaying ? Theme.highlight : (itemMa.containsMouse ? Theme.surfaceHover : "transparent")

        Row {
            anchors.fill: parent
            anchors.margins: 4
            spacing: 8

            // 封面缩略图
            Rectangle {
                width: Theme.thumbnailWidth
                height: parent.height
                radius: 4
                color: Theme.background

                Image {
                    anchors.fill: parent
                    fillMode: Image.PreserveAspectFit
                    source: hasThumbnail ? thumbnail : ""
                    cache: false
                }
            }

            // 文件信息
            Column {
                width: parent.width - Theme.thumbnailWidth - 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Label {
                    width: parent.width
                    text: name
                    color: Theme.textPrimary
                    font.pixelSize: Theme.fontSizeTitle
                    elide: Text.ElideRight
                }

                Row {
                    spacing: 12

                    Label {
                        text: durationText
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSizeSecondary
                    }

                    Label {
                        text: sizeText
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSizeSecondary
                    }
                }
            }
        }

        MouseArea {
            id: itemMa
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: function(mouse) {
                if (mouse.button === Qt.RightButton) {
                    // 右键：弹出视频详情小窗口
                    playlistView.detailName = name
                    playlistView.detailDuration = durationText
                    playlistView.detailSize = sizeText
                    // 分辨率：长×宽（resolution 角色已格式化为 "W×H"）
                    playlistView.detailResolution = (resolution && resolution !== "0×0")
                        ? resolution : "未知"
                    // 帧率：整数显示为整数，非整数保留两位小数
                    playlistView.detailFrameRate = frameRate > 0
                        ? (frameRate % 1 === 0 ? frameRate + " fps" : frameRate.toFixed(2) + " fps")
                        : "未知"
                    // 编码格式
                    playlistView.detailCodec = codec ? codec : "未知"
                    var pos = mapToItem(playlistView, mouse.x, mouse.y)
                    // 限制在视图范围内，避免弹出窗口超出边界
                    infoPopup.x = Math.max(4, Math.min(pos.x, playlistView.width - infoPopup.width - 4))
                    infoPopup.y = Math.max(4, Math.min(pos.y, playlistView.height - infoPopup.height - 4))
                    infoPopup.open()
                } else {
                    playerCore.playVideo(index)
                }
            }
        }
    }

    // 空状态
    Label {
        anchors.centerIn: parent
        text: "No videos found"
        color: Theme.textDisabled
        font.pixelSize: Theme.fontSizeTitle
        visible: playlistView.count === 0
    }
}