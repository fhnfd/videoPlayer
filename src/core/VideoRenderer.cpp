#include "VideoRenderer.h"
#include <QSGSimpleTextureNode>
#include <QSGTexture>
#include <QQuickWindow>
#include <QDebug>

VideoRenderer::VideoRenderer(QQuickItem* parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    setAcceptedMouseButtons(Qt::AllButtons);
    setAcceptHoverEvents(true);
}

VideoRenderer::~VideoRenderer()
{
    delete m_texture;
}

QImage VideoRenderer::frame() const
{
    QMutexLocker locker(&m_mutex);
    return m_frame;
}

void VideoRenderer::setFrame(const QImage& frame)
{
    {
        QMutexLocker locker(&m_mutex);
        m_frame = frame;
    }
    emit frameChanged();
    update();
}

void VideoRenderer::releaseResources()
{
    delete m_texture;
    m_texture = nullptr;
}

QSGNode* VideoRenderer::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*)
{
    QMutexLocker locker(&m_mutex);
    QRectF rect = boundingRect();

    if (m_frame.isNull()) {
        delete oldNode;
        return nullptr;
    }

    QSGSimpleTextureNode* node = static_cast<QSGSimpleTextureNode*>(oldNode);
    if (!node) {
        node = new QSGSimpleTextureNode();
        node->setOwnsTexture(false);
    }

    // 仅在帧变化时重建纹理
    delete m_texture;
    m_texture = nullptr;

    QQuickWindow* win = window();
    if (!win) {
        node->setRect(rect);
        return node;
    }

    m_texture = win->createTextureFromImage(m_frame, QQuickWindow::TextureHasAlphaChannel);
    if (m_texture) {
        node->setTexture(m_texture);
    }
    node->setRect(rect);

    return node;
}