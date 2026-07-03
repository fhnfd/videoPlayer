#include "PlaylistModel.h"
#include "core/MediaPlayerCore.h"
#include "utils/FormatHelper.h"

PlaylistModel::PlaylistModel(MediaPlayerCore* core, QObject* parent)
    : QAbstractListModel(parent)
    , m_core(core)
{
    connect(m_core, &MediaPlayerCore::videoListChanged, this, &PlaylistModel::onVideoListChanged);
    connect(m_core, &MediaPlayerCore::currentVideoIndexChanged, this, [this]() {
        int oldIndex = m_currentIndex;
        m_currentIndex = m_core->currentVideoIndex();
        if (oldIndex >= 0 && oldIndex < m_videoList.size()) {
            QModelIndex idx = index(oldIndex);
            emit dataChanged(idx, idx, {IsPlayingRole});
        }
        if (m_currentIndex >= 0 && m_currentIndex < m_videoList.size()) {
            QModelIndex idx = index(m_currentIndex);
            emit dataChanged(idx, idx, {IsPlayingRole});
        }
    });
}

int PlaylistModel::rowCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent)
    return m_videoList.size();
}

QVariant PlaylistModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_videoList.size())
        return QVariant();

    const VideoInfo& info = m_videoList.at(index.row());

    switch (role) {
    case NameRole:
        return info.fileName;
    case PathRole:
        return info.filePath;
    case DurationRole:
        return info.durationMs;
    case DurationTextRole:
        return FormatHelper::formatDuration(info.durationMs);
    case SizeRole:
        return info.fileSize;
    case SizeTextRole:
        return FormatHelper::formatFileSize(info.fileSize);
    case ThumbnailRole: {
        // R3: 返回 image:// URL 字符串（QML Image.source 可用），而非 QImage QVariant。
        // pre-fix 返回 QVariant::fromValue(QImage)，QML Image.source 无法消费 -> 黑屏。
        return info.hasThumbnail ? QVariant(info.thumbnailUrl) : QVariant(QString());
    }
    case HasThumbnailRole:
        return info.hasThumbnail;
    case ResolutionRole:
        return QString("%1×%2").arg(info.width).arg(info.height);
    case FrameRateRole:
        return info.frameRate;
    case CodecRole:
        return info.codecName;
    case IsPlayingRole:
        return index.row() == m_currentIndex;
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> PlaylistModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {PathRole, "path"},
        {DurationRole, "duration"},
        {DurationTextRole, "durationText"},
        {SizeRole, "size"},
        {SizeTextRole, "sizeText"},
        {ThumbnailRole, "thumbnail"},
        {HasThumbnailRole, "hasThumbnail"},
        {ResolutionRole, "resolution"},
        {FrameRateRole, "frameRate"},
        {CodecRole, "codec"},
        {IsPlayingRole, "isPlaying"}
    };
}

void PlaylistModel::setVideoList(const QList<VideoInfo>& list)
{
    beginResetModel();
    m_videoList = list;
    endResetModel();
}

void PlaylistModel::setCurrentIndex(int index)
{
    int oldIndex = m_currentIndex;
    m_currentIndex = index;
    if (oldIndex >= 0 && oldIndex < m_videoList.size()) {
        QModelIndex idx = this->index(oldIndex);
        emit dataChanged(idx, idx, {IsPlayingRole});
    }
    if (m_currentIndex >= 0 && m_currentIndex < m_videoList.size()) {
        QModelIndex idx = this->index(m_currentIndex);
        emit dataChanged(idx, idx, {IsPlayingRole});
    }
}

void PlaylistModel::updateThumbnail(const QString& path, const QImage& img)
{
    for (int i = 0; i < m_videoList.size(); ++i) {
        if (m_videoList[i].filePath == path) {
            m_videoList[i].thumbnail = img;
            m_videoList[i].hasThumbnail = true;
            QModelIndex idx = index(i);
            emit dataChanged(idx, idx, {ThumbnailRole, HasThumbnailRole});
            break;
        }
    }
}

void PlaylistModel::onVideoListChanged()
{
    // 必须先更新索引再重置模型：endResetModel() 会触发 delegate 重新读取 isPlaying,
    // 若此时 m_currentIndex 仍是旧值，高亮会落在过滤后列表的错误位置上。
    m_currentIndex = m_core->currentVideoIndex();
    setVideoList(m_core->videoList());
}