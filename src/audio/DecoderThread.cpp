// src/audio/DecoderThread.cpp
#include "DecoderThread.h"

#include <QAudioDecoder>
#include <QAudioFormat>
#include <QIODevice>
#include <QUrl>

namespace navplayer::audio {

DecoderThread::DecoderThread(QObject* parent) : QObject(parent) {
    m_dec = new QAudioDecoder(this);

    // Force a stable downstream format. AudioEngine builds a QAudioSink with
    // the same format so DspChain can rely on float32 interleaved.
    QAudioFormat fmt;
    fmt.setSampleRate(48000);
    fmt.setChannelCount(2);
    fmt.setSampleFormat(QAudioFormat::Float);
    m_dec->setAudioFormat(fmt);

    connect(m_dec, &QAudioDecoder::bufferReady,
            this, &DecoderThread::onBufferReady);
    connect(m_dec, &QAudioDecoder::finished,
            this, &DecoderThread::onFinished);
    connect(m_dec, QOverload<QAudioDecoder::Error>::of(&QAudioDecoder::error),
            this, [this](QAudioDecoder::Error){ onError(); });
}

DecoderThread::~DecoderThread() = default;

void DecoderThread::startFromFile(const QString& path) {
    stop();
    m_emittedFormat = false;
    m_dec->setSource(QUrl::fromLocalFile(path));
    m_dec->start();
}

void DecoderThread::startFromDevice(QIODevice* device) {
    stop();
    m_emittedFormat = false;
    m_externalDev = device;
    m_dec->setSourceDevice(device);
    m_dec->start();
}

void DecoderThread::stop() {
    m_dec->stop();
}

void DecoderThread::onBufferReady() {
    while (m_dec->bufferAvailable()) {
        auto buf = m_dec->read();
        if (!m_emittedFormat) {
            emit formatKnown(buf.format());
            m_emittedFormat = true;
        }
        emit bufferReady(buf);
    }
}

void DecoderThread::onFinished() { emit finished(); }

void DecoderThread::onError() {
    emit errorOccurred(m_dec->errorString());
}

} // namespace navplayer::audio
