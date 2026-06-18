// src/audio/FftAnalyzer.h
//
// Pulls the latest PCM frames from PcmTap, applies a Hann window, runs a
// 1024-point real FFT via KissFFT, log-bins the magnitudes, smooths with
// peak-decay, and exposes the output as a Q_PROPERTY array for QML.
//
// Also exposes raw waveform samples and per-band energies (bass/mid/treble +
// RMS) for the shader visualizer.

#pragma once

#include <QObject>
#include <QVector>
#include <QTimer>
#include <vector>

struct kiss_fftr_state;
typedef kiss_fftr_state* kiss_fftr_cfg;

namespace navplayer::audio {

class PcmTap;

class FftAnalyzer : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVector<qreal> magnitudes READ magnitudes NOTIFY updated)
    Q_PROPERTY(QVector<qreal> waveform   READ waveform   NOTIFY updated)
    Q_PROPERTY(qreal bassEnergy   READ bassEnergy   NOTIFY updated)
    Q_PROPERTY(qreal midEnergy    READ midEnergy    NOTIFY updated)
    Q_PROPERTY(qreal trebleEnergy READ trebleEnergy NOTIFY updated)
    Q_PROPERTY(qreal rms          READ rms          NOTIFY updated)
public:
    explicit FftAnalyzer(PcmTap* tap, QObject* parent = nullptr);
    ~FftAnalyzer() override;

    QVector<qreal> magnitudes() const { return m_outBins; }
    QVector<qreal> waveform()   const { return m_outWave; }
    qreal bassEnergy()   const { return m_bass; }
    qreal midEnergy()    const { return m_mid; }
    qreal trebleEnergy() const { return m_treble; }
    qreal rms()          const { return m_rms; }

    Q_INVOKABLE void setBinCount(int bins);

signals:
    void updated();

private slots:
    void tick();

private:
    PcmTap*  m_tap = nullptr;
    QTimer   m_timer;

    static constexpr int kFftSize = 1024;
    int      m_bins = 64;
    std::vector<float>   m_window;       // Hann
    std::vector<float>   m_mono;         // size kFftSize
    std::vector<float>   m_freq;         // size kFftSize/2+1, magnitudes
    QVector<qreal>       m_outBins;
    QVector<qreal>       m_outWave;
    qreal                m_bass = 0, m_mid = 0, m_treble = 0, m_rms = 0;
    kiss_fftr_cfg        m_cfg = nullptr;
};

} // namespace navplayer::audio
