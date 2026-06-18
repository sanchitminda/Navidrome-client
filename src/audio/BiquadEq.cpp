// src/audio/BiquadEq.cpp
#include "BiquadEq.h"

#include <cmath>
#include <algorithm>

namespace navplayer::audio {

namespace {

constexpr double kPi = 3.14159265358979323846;

} // anonymous

// RBJ peaking-EQ biquad (audio EQ cookbook). Robert Bristow-Johnson, public
// domain. Returns normalized {b0,b1,b2,a1,a2} with a0 == 1.
BiquadEq::Coeffs BiquadEq::rbjPeaking(double sr, double f0, double q, double gainDb) {
    const double A     = std::pow(10.0, gainDb / 40.0);
    const double w0    = 2.0 * kPi * f0 / sr;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * q);

    const double b0 =  1.0 + alpha * A;
    const double b1 = -2.0 * cosW0;
    const double b2 =  1.0 - alpha * A;
    const double a0 =  1.0 + alpha / A;
    const double a1 = -2.0 * cosW0;
    const double a2 =  1.0 - alpha / A;

    BiquadEq::Coeffs c;
    c.b0 = b0 / a0;
    c.b1 = b1 / a0;
    c.b2 = b2 / a0;
    c.a1 = a1 / a0;
    c.a2 = a2 / a0;
    return c;
}

void BiquadEq::configure(int sampleRate, const std::vector<double>& freqs) {
    m_sampleRate = sampleRate;
    m_freqs      = freqs;
    if (m_q.size()           != freqs.size()) m_q.assign(freqs.size(), 1.41);
    if (m_targetGain.size()  != freqs.size()) m_targetGain.assign(freqs.size(), 0.0);
    if (m_currentGain.size() != freqs.size()) m_currentGain = m_targetGain;
    m_coeffs.assign(freqs.size(), {});
    m_state.assign(freqs.size() * 2, {});  // up to stereo
    for (int i = 0; i < int(freqs.size()); ++i) recompute(i);
}

void BiquadEq::setGainsDb(const std::vector<double>& gainsDb) {
    const int n = std::min(int(gainsDb.size()), int(m_targetGain.size()));
    for (int i = 0; i < n; ++i) m_targetGain[i] = gainsDb[i];
}

void BiquadEq::setQs(const std::vector<double>& qs) {
    const int n = std::min(int(qs.size()), int(m_q.size()));
    for (int i = 0; i < n; ++i) m_q[i] = qs[i];
    for (int i = 0; i < n; ++i) recompute(i);
}

void BiquadEq::recompute(int band) {
    m_coeffs[band] = rbjPeaking(m_sampleRate, m_freqs[band],
                                 m_q[band], m_currentGain[band]);
}

void BiquadEq::processInterleaved(float* samples, std::size_t frameCount,
                                   int channels) {
    if (!m_enabled || m_freqs.empty() || channels < 1 || channels > 2) return;
    const int B = int(m_freqs.size());

    // Smooth gain toward target.  alpha = 1 - exp(-1/(sr*tau))
    const double tau   = kSmoothMs / 1000.0;
    const double alpha = 1.0 - std::exp(-1.0 / (m_sampleRate * tau));

    for (std::size_t f = 0; f < frameCount; ++f) {
        for (int b = 0; b < B; ++b) {
            // smooth & re-derive coefficients only when target differs
            if (std::fabs(m_currentGain[b] - m_targetGain[b]) > 1e-4) {
                m_currentGain[b] += alpha * (m_targetGain[b] - m_currentGain[b]);
                recompute(b);
            }
            const auto& c = m_coeffs[b];
            for (int ch = 0; ch < channels; ++ch) {
                auto& st = m_state[b * 2 + ch];
                const float in = samples[f * channels + ch];
                const double y = c.b0 * in + c.b1 * st.x1 + c.b2 * st.x2
                                  - c.a1 * st.y1 - c.a2 * st.y2;
                st.x2 = st.x1; st.x1 = in;
                st.y2 = st.y1; st.y1 = y;
                samples[f * channels + ch] = float(y);
            }
        }
    }
}

} // namespace navplayer::audio
