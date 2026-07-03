#ifndef VIDEORENDERER_H
#define VIDEORENDERER_H

#include <QQuickItem>
#include <QImage>
#include <QMutex>

class QSGTexture;

class VideoRenderer : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QImage frame READ frame WRITE setFrame NOTIFY frameChanged)

public:
    explicit VideoRenderer(QQuickItem* parent = nullptr);
    ~VideoRenderer() override;

    QImage frame() const;
    void setFrame(const QImage& frame);

signals:
    void frameChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;
    void releaseResources() override;

private:
    mutable QMutex m_mutex;
    QImage m_frame;
    QSGTexture* m_texture = nullptr;
};

#endif // VIDEORENDERER_H