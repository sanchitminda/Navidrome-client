// src/audio/BiquadEq.h
//
// Cascaded peaking biquads — the canonical RBJ EQ cookbook implementation.
// Each band is a stereo (L/R) Direct-Form-I biquad with parameters:
//   freq   : center frequency Hz
//   q      : quality factor (≈1.41 by default)
//   gainDb : peak gain in dB (negative cuts, positive boosts)
//
// Coefficient updates are smoothed (one-pole 10 ms) on the gain target so
// dragging an EQ slider doesn't introduce zipper noise.

#pragma once

#include <vector>
#include <cstddef>

namespace navplayer::audio {

class BiquadEq {
public:
    void configure(int sampleRate, const std::vector<double>& freqs);
    void setGainsDb(const std::vector<double>& gainsDb);   // length == bands
    void setQs(const std::vector<double>& qs);             // length == bands
    void setEnabled(bool enabled) { m_enabled = enabled; }
    bool enabled() const { return m_enabled; }

    /// In-place processing on stereo interleaved float32 samples.
    void processInterleaved(float* samples, std::size_t frameCount,
                             int channels);

    int  bands() const { return int(m_freqs.size()); }
    const std::vector<double>& freqs()  const { return m_freqs; }
    const std::vector<double>& gains()  const { return m_targetGain; }
    const std::vector<double>& qs()     const { return m_q; }

private:
    struct Coeffs { double b0=1, b1=0, b2=0, a1=0, a2=0; };
    struct State  { double x1=0, x2=0, y1=0, y2=0; };

    void recompute(int band);
    static Coeffs rbjPeaking(double sr, double f0, double q, double gainDb);

    int m_sampleRate = 48000;
    bool m_enabled = false;

    std::vector<double> m_freqs;
    std::vector<double> m_q;
    std::vector<double> m_targetGain;     // dB target
    std::vector<double> m_currentGain;    // dB smoothed
    std::vector<Coeffs> m_coeffs;
    // m_state[band*channels + ch]
    std::vector<State>  m_state;

    static constexpr double kSmoothMs = 10.0;
};

} // namespace navplayer::audio
