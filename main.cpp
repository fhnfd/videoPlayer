#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QPainter>
#include "core/MediaPlayerCore.h"
#include "core/VideoRenderer.h"
#include "models/PlaylistModel.h"
#include "utils/FFmpegLog.h"
#include "utils/Theme.h"

int main(int argc, char *argv[])
{
    // 设置 FFmpeg 日志回调
    FFmpegLog::installCallback();

    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    // 设置 Qt Quick 样式
    QQuickStyle::setStyle("Basic");

    // 注册 C++ 类型到 QML
    qmlRegisterType<VideoRenderer>("videoPlayer", 1, 0, "VideoRenderer");

    // 创建播放核心
    MediaPlayerCore playerCore;
    PlaylistModel playlistModel(&playerCore);

    QQmlApplicationEngine engine;

    // 创建 Theme 对象，使用 C++ 类避免 QQmlComponent 异步加载导致的 undefined 问题
    Theme theme;
    qmlRegisterSingletonInstance("videoPlayer", 1, 0, "Theme", &theme);

    engine.rootContext()->setContextProperty("playerCore", &playerCore);
    engine.rootContext()->setContextProperty("playlistModel", &playlistModel);

    // 注册缩略图 image provider，把 C++ 侧 QImage 通过 image://thumbnail/<id> 暴露给 QML Image。
    // engine 取得 provider 所有权（playerCore 不再 delete，析构顺序：engine 先析构删除 provider）。
    engine.addImageProvider("thumbnail", playerCore.imageProvider());

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    // 系统托盘图标（必须在 loadFromModule 之前创建和连接信号）
    QSystemTrayIcon* trayIcon = new QSystemTrayIcon(&app);

    // 用程序化图标（蓝色圆角矩形 + 白色播放三角）
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    {
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setBrush(QColor("#0078D4"));
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(4, 4, 24, 24, 6, 6);
        painter.setBrush(QColor("#FFFFFF"));
        QPolygon triangle;
        triangle << QPoint(13, 10) << QPoint(13, 22) << QPoint(22, 16);
        painter.drawPolygon(triangle);
    }
    trayIcon->setIcon(QIcon(pixmap));
    trayIcon->setToolTip("Video Player");

    QMenu* trayMenu = new QMenu();
    QAction* showAction = trayMenu->addAction("显示窗口");
    QAction* quitAction = trayMenu->addAction("退出");
    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();

    // 获取窗口并连接托盘事件（必须在 loadFromModule 之前连接）
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
        [&](QObject* obj, const QUrl&) {
            QQuickWindow* window = qobject_cast<QQuickWindow*>(obj);
            if (!window) return;

            // 设置窗口图标（确保任务栏显示）
            window->setIcon(QIcon(pixmap));

            QObject::connect(trayIcon, &QSystemTrayIcon::activated,
                [window](QSystemTrayIcon::ActivationReason reason) {
                    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
                        window->show();
                        window->raise();
                        window->requestActivate();
                    }
                });

            QObject::connect(showAction, &QAction::triggered, [window]() {
                window->show();
                window->raise();
                window->requestActivate();
            });

            QObject::connect(quitAction, &QAction::triggered, &app, &QApplication::quit);
        });

    engine.loadFromModule("videoPlayer", "Main");

    return app.exec();
}