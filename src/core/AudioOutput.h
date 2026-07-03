#ifndef AUDIOOUTPUT_H
#define AUDIOOUTPUT_H

#include <QObject>
#include <QAudioSink>
#include <QIODevice>
#include <QMutex>
#include <QByteArray>
#include <QAudioDevice>

class AudioOutput : public QObject
{
    Q_OBJECT

public:
    explicit AudioOutput(QObject* parent = nullptr);
    ~AudioOutput();

    void start();
    void stop();
    void setVolume(qreal volume);
    void setMuted(bool muted);
    qreal volume() const { return m_volume; }
    bool isMuted() const { return m_muted; }

    // 写入音频数据
    void writeData(const QByteArray& data);

    void setSampleRate(int rate) { m_sampleRate = rate; }
    void setChannelCount(int count) { m_channelCount = count; }

private:
    QAudioSink* m_audioSink = nullptr;
    QIODevice* m_audioDevice = nullptr;
    QAudioFormat m_format;

    qreal m_volume = 1.0;
    bool m_muted = false;
    int m_sampleRate = 44100;
    int m_channelCount = 2;
};

#endif // AUDIOOUTPUT_H