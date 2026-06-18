// src/audio/FftAnalyzer.cpp
#include "FftAnalyzer.h"
#include "PcmTap.h"

#include <kiss_fftr.h>

#include <cmath>
#include <algorithm>

namespace navplayer::audio {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

FftAnalyzer::FftAnalyzer(PcmTap* tap, QObject* parent)
    : QObject(parent), m_tap(tap) {
    m_window.resize(kFftSize);
    for (int i = 0; i < kFftSize; ++i)
        m_window[i] = float(0.5 * (1.0 - std::cos(2.0 * kPi * i / (kFftSize - 1))));
    m_mono.resize(kFftSize);
    m_freq.resize(kFftSize / 2 + 1);
    m_outBins.resize(m_bins);
    m_outWave.resize(256);
    m_cfg = kiss_fftr_alloc(kFftSize, 0, nullptr, nullptr);
    m_timer.setInterval(16);  // ~60 Hz
    connect(&m_timer, &QTimer::timeout, this, &FftAnalyzer::tick);
    m_timer.start();
}

FftAnalyzer::~FftAnalyzer() {
    if (m_cfg) kiss_fftr_free(m_cfg);
}

void FftAnalyzer::setBinCount(int bins) {
    m_bins = std::clamp(bins, 16, 256);
    m_outBins.resize(m_bins);
}

void FftAnalyzer::tick() {
    if (!m_tap) return;
    const int ch = m_tap->channels();
    if (ch <= 0) return;

    std::vector<float> tmp(std::size_t(kFftSize) * ch);
    auto frames = m_tap->peekLatest(tmp.data(), kFftSize);
    if (frames < std::size_t(kFftSize)) return;

    // Downmix to mono and apply Hann window.
    double rmsAcc = 0.0;
    for (int i = 0; i < kFftSize; ++i) {
        double s = 0.0;
        for (int c = 0; c < ch; ++c) s += tmp[i * ch + c];
        s /= ch;
        rmsAcc += s * s;
        m_mono[i] = float(s) * m_window[i];
    }
    m_rms = std::sqrt(rmsAcc / kFftSize);

    std::vector<kiss_fft_cpx> spec(m_freq.size());
    kiss_fftr(m_cfg, m_mono.data(), spec.data());
    for (size_t i = 0; i < m_freq.size(); ++i) {
        const double mag = std::hypot(spec[i].r, spec[i].i) / kFftSize;
        m_freq[i] = float(mag);
    }

    // Log-spaced bins between 30 Hz and Nyquist
    const int half = int(m_freq.size()) - 1;
    const double lo = std::log(30.0);
    const double hi = std::log(double(half));   // bin index, not Hz, OK for shape
    for (int b = 0; b < m_bins; ++b) {
        double t0 = lo + (hi - lo) * (double(b)     / m_bins);
        double t1 = lo + (hi - lo) * (double(b + 1) / m_bins);
        int i0 = std::max(1, int(std::round(std::exp(t0))));
        int i1 = std::min(half, int(std::round(std::exp(t1))));
        if (i1 <= i0) i1 = i0 + 1;
        double sum = 0;
        for (int k = i0; k < i1; ++k) sum += m_freq[k];
        const double mag = sum / (i1 - i0);
        const double db  = 20.0 * std::log10(mag + 1e-9);
        const double v   = std::clamp((db + 60.0) / 60.0, 0.0, 1.0);
        // peak-decay smoothing
        const double prev = m_outBins[b];
        m_outBins[b] = (v > prev) ? v : prev * 0.85 + v * 0.15;
    }

    // Time-domain waveform downsampled
    const int ws = m_outWave.size();
    for (int i = 0; i < ws; ++i) {
        const int idx = (i * kFftSize) / ws;
        m_outWave[i]  = qreal(tmp[idx * ch]);
    }

    // Energies — average absolute magnitudes per band.
    auto bandEnergy = [&](double fLo, double fHi) {
        // Approximate frequency to bin for default 48 kHz; visualizers don't
        // need precision here.
        const int nyq = 24000;
        int b0 = std::max(1, int(double(half) * fLo / nyq));
        int b1 = std::min(half, int(double(half) * fHi / nyq));
        double s = 0;
        for (int k = b0; k < b1; ++k) s += m_freq[k];
        return s / std::max(1, b1 - b0);
    };
    m_bass   = bandEnergy(20,    250);
    m_mid    = bandEnergy(250,  2500);
    m_treble = bandEnergy(2500, 12000);

    emit updated();
}

} // namespace navplayer::audio
