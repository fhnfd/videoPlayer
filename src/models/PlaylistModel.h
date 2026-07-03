#ifndef PLAYLISTMODEL_H
#define PLAYLISTMODEL_H

#include <QAbstractListModel>
#include <QList>
#include "models/VideoInfo.h"

class MediaPlayerCore;

class PlaylistModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        PathRole,
        DurationRole,
        DurationTextRole,
        SizeRole,
        SizeTextRole,
        ThumbnailRole,
        HasThumbnailRole,
        ResolutionRole,
        FrameRateRole,
        CodecRole,
        IsPlayingRole
    };

    explicit PlaylistModel(MediaPlayerCore* core, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setVideoList(const QList<VideoInfo>& list);
    void setCurrentIndex(int index);
    void updateThumbnail(const QString& path, const QImage& img);

private slots:
    void onVideoListChanged();

private:
    MediaPlayerCore* m_core;
    QList<VideoInfo> m_videoList;
    int m_currentIndex = -1;
};

#endif // PLAYLISTMODEL_H