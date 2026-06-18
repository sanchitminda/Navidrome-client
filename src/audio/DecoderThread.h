// src/audio/DecoderThread.h
//
// Wraps QAudioDecoder on a worker thread. The input QIODevice is either a
// streamed QNetworkReply (with TrackCache writing a sidecar copy in parallel)
// or a local cached file. Decoded buffers are emitted as Qt-converted
// QAudioBuffer instances; AudioEngine routes them through DspChain to
// QAudioSink.

#pragma once

#include <QObject>
#include <QAudioBuffer>
#include <QAudioFormat>
#include <QString>
#include <QPointer>

class QAudioDecoder;
class QIODevice;

namespace navplayer::audio {

class DecoderThread : public QObject {
    Q_OBJECT
public:
    explicit DecoderThread(QObject* parent = nullptr);
    ~DecoderThread() override;

public slots:
    void startFromFile(const QString& path);
    void startFromDevice(QIODevice* device);
    void stop();

signals:
    void formatKnown(const QAudioFormat& fmt);
    void bufferReady(const QAudioBuffer& buffer);
    void finished();
    void errorOccurred(const QString& message);

private slots:
    void onBufferReady();
    void onFinished();
    void onError();

private:
    QAudioDecoder* m_dec = nullptr;
    QPointer<QIODevice> m_externalDev;
    bool           m_emittedFormat = false;
};

} // namespace navplayer::audio
