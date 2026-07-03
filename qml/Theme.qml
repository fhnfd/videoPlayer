import QtQuick

QtObject {
    // 颜色
    readonly property color background: "#1E1E1E"
    readonly property color surface: "#2D2D2D"
    readonly property color surfaceHover: "#3D3D3D"
    readonly property color surfacePressed: "#4D4D4D"
    readonly property color primary: "#0078D4"
    readonly property color primaryHover: "#1A8CE8"
    readonly property color textPrimary: "#FFFFFF"
    readonly property color textSecondary: "#AAAAAA"
    readonly property color textDisabled: "#666666"
    readonly property color divider: "#3D3D3D"
    readonly property color progressFill: "#0078D4"
    readonly property color progressBg: "#3D3D3D"
    readonly property color error: "#E81123"
    readonly property color highlight: "rgba(0, 120, 212, 0.3)"

    // 字体
    readonly property int fontSizeTitle: 13
    readonly property int fontSizeSecondary: 11
    readonly property int fontSizeControl: 12

    // 圆角
    readonly property int radiusButton: 6
    readonly property int radiusPanel: 8
    readonly property int radiusProgress: 4

    // 尺寸
    readonly property int titleBarHeight: 36
    readonly property int controlBarHeight: 48
    readonly property int sidebarWidth: 300
    readonly property int thumbnailWidth: 80
    readonly property int thumbnailHeight: 45
}