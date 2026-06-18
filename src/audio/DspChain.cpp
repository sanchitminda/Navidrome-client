// src/audio/DspChain.cpp
#include "DspChain.h"
#include "PcmTap.h"

#include <QAudioBuffer>
#include <QAudioFormat>
#include <cmath>
#include <cstring>
#include <algorithm>

namespace navplayer::audio {

DspChain::DspChain(BiquadEq* eq, PcmTap* tap) : m_eq(eq), m_tap(tap) {}

void DspChain::setReplayGainDb(double db) {
    m_replayGainLin = std::pow(10.0, db / 20.0);
}
void DspChain::setMasterVolume(double v) { m_volume = std::clamp(v, 0.0, 1.0); }
void DspChain::setEqEnabled(bool e) { if (m_eq) m_eq->setEnabled(e); }

namespace {

template<typename T>
void toFloat(const T* in, std::size_t n, float* out, float scale) {
    for (std::size_t i = 0; i < n; ++i) out[i] = float(in[i]) * scale;
}

} // anonymous

void DspChain::process(const QAudioBuffer& in,
                        std::vector<float>* out, int* channels, int* sampleRate) {
    const QAudioFormat fmt = in.format();
    const int  ch   = fmt.channelCount();
    const int  sr   = fmt.sampleRate();
    const auto sf   = fmt.sampleFormat();
    const std::size_t frames = std::size_t(in.frameCount());
    const std::size_t total  = frames * std::size_t(ch);

    out->resize(total);
    *channels   = ch;
    *sampleRate = sr;

    switch (sf) {
        case QAudioFormat::Int16:
            toFloat<qint16>(in.constData<qint16>(), total, out->data(), 1.0f / 32768.0f);
            break;
        case QAudioFormat::Int32:
            toFloat<qint32>(in.constData<qint32>(), total, out->data(),
                              float(1.0 / 2147483648.0));
            break;
        case QAudioFormat::UInt8: {
            const auto* p = in.constData<quint8>();
            for (std::size_t i = 0; i < total; ++i)
                (*out)[i] = (float(p[i]) - 128.0f) / 128.0f;
            break;
        }
        case QAudioFormat::Float:
            std::memcpy(out->data(), in.constData<float>(), total * sizeof(float));
            break;
        default:
            std::fill(out->begin(), out->end(), 0.0f);
            break;
    }

    // EQ → replay-gain → volume → tap
    if (m_eq) m_eq->processInterleaved(out->data(), frames, ch);

    const float gain = float(m_replayGainLin * m_volume);
    if (std::fabs(gain - 1.0f) > 1e-4f) {
        for (auto& s : *out) s *= gain;
    }

    if (m_tap && m_tap->channels() == ch) m_tap->push(out->data(), frames);
}

} // namespace navplayer::audio
