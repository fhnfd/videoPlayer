#include "AudioOutput.h"
#include <QAudioDevice>
#include <QMediaDevices>
#include <QDebug>

AudioOutput::AudioOutput(QObject* parent)
    : QObject(parent)
{
    QAudioDevice device = QMediaDevices::defaultAudioOutput();

    m_format.setSampleRate(m_sampleRate);
    m_format.setChannelCount(m_channelCount);
    m_format.setSampleFormat(QAudioFormat::Int16);

    m_audioSink = new QAudioSink(device, m_format, this);
    m_audioSink->setBufferSize(8192 * 4);
}

AudioOutput::~AudioOutput()
{
    stop();
}

void AudioOutput::start()
{
    if (m_audioSink) {
        m_audioDevice = m_audioSink->start();
        if (m_audioDevice) {
            m_audioSink->setVolume(m_volume);
        }
    }
}

void AudioOutput::stop()
{
    if (m_audioSink) {
        m_audioSink->stop();
        m_audioDevice = nullptr;
    }
}

void AudioOutput::setVolume(qreal volume)
{
    m_volume = qBound(0.0, volume, 1.0);
    if (m_audioSink) {
        m_audioSink->setVolume(m_muted ? 0.0 : m_volume);
    }
}

void AudioOutput::setMuted(bool muted)
{
    m_muted = muted;
    if (m_audioSink) {
        m_audioSink->setVolume(m_muted ? 0.0 : m_volume);
    }
}

void AudioOutput::writeData(const QByteArray& data)
{
    if (m_audioDevice && m_audioDevice->isOpen()) {
        m_audioDevice->write(data);
    }
}