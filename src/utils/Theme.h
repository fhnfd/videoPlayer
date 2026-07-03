#ifndef THEME_H
#define THEME_H

#include <QObject>
#include <QColor>

class Theme : public QObject
{
    Q_OBJECT

    // 颜色
    Q_PROPERTY(QColor background READ background CONSTANT)
    Q_PROPERTY(QColor surface READ surface CONSTANT)
    Q_PROPERTY(QColor surfaceHover READ surfaceHover CONSTANT)
    Q_PROPERTY(QColor surfacePressed READ surfacePressed CONSTANT)
    Q_PROPERTY(QColor primary READ primary CONSTANT)
    Q_PROPERTY(QColor primaryHover READ primaryHover CONSTANT)
    Q_PROPERTY(QColor textPrimary READ textPrimary CONSTANT)
    Q_PROPERTY(QColor textSecondary READ textSecondary CONSTANT)
    Q_PROPERTY(QColor textDisabled READ textDisabled CONSTANT)
    Q_PROPERTY(QColor divider READ divider CONSTANT)
    Q_PROPERTY(QColor progressFill READ progressFill CONSTANT)
    Q_PROPERTY(QColor progressBg READ progressBg CONSTANT)
    Q_PROPERTY(QColor error READ error CONSTANT)
    Q_PROPERTY(QColor highlight READ highlight CONSTANT)

    // 字体
    Q_PROPERTY(int fontSizeTitle READ fontSizeTitle CONSTANT)
    Q_PROPERTY(int fontSizeSecondary READ fontSizeSecondary CONSTANT)
    Q_PROPERTY(int fontSizeControl READ fontSizeControl CONSTANT)

    // 圆角
    Q_PROPERTY(int radiusButton READ radiusButton CONSTANT)
    Q_PROPERTY(int radiusPanel READ radiusPanel CONSTANT)
    Q_PROPERTY(int radiusProgress READ radiusProgress CONSTANT)

    // 尺寸
    Q_PROPERTY(int titleBarHeight READ titleBarHeight CONSTANT)
    Q_PROPERTY(int controlBarHeight READ controlBarHeight CONSTANT)
    Q_PROPERTY(int sidebarWidth READ sidebarWidth CONSTANT)
    Q_PROPERTY(int thumbnailWidth READ thumbnailWidth CONSTANT)
    Q_PROPERTY(int thumbnailHeight READ thumbnailHeight CONSTANT)

public:
    explicit Theme(QObject *parent = nullptr);

    // 颜色
    QColor background() const { return QColor("#1E1E1E"); }
    QColor surface() const { return QColor("#2D2D2D"); }
    QColor surfaceHover() const { return QColor("#3D3D3D"); }
    QColor surfacePressed() const { return QColor("#4D4D4D"); }
    QColor primary() const { return QColor("#0078D4"); }
    QColor primaryHover() const { return QColor("#1A8CE8"); }
    QColor textPrimary() const { return QColor("#FFFFFF"); }
    QColor textSecondary() const { return QColor("#AAAAAA"); }
    QColor textDisabled() const { return QColor("#666666"); }
    QColor divider() const { return QColor("#3D3D3D"); }
    QColor progressFill() const { return QColor("#0078D4"); }
    QColor progressBg() const { return QColor("#3D3D3D"); }
    QColor error() const { return QColor("#E81123"); }
    QColor highlight() const { return QColor(0, 120, 212, 77); } // rgba(0, 120, 212, 0.3)

    // 字体
    int fontSizeTitle() const { return 13; }
    int fontSizeSecondary() const { return 11; }
    int fontSizeControl() const { return 12; }

    // 圆角
    int radiusButton() const { return 6; }
    int radiusPanel() const { return 8; }
    int radiusProgress() const { return 4; }

    // 尺寸
    int titleBarHeight() const { return 36; }
    int controlBarHeight() const { return 58; }
    int sidebarWidth() const { return 300; }
    int thumbnailWidth() const { return 80; }
    int thumbnailHeight() const { return 45; }
};

#endif // THEME_H