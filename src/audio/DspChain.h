// src/audio/DspChain.h
//
// One QAudioBuffer in, processed buffer out. Owns the EQ, replay-gain
// constant, and a tap into PcmTap for visualizers. Channel-format conversion
// to interleaved float32 is done here so downstream stages (BiquadEq) can
// stay simple.

#pragma once

#include "BiquadEq.h"
#include <vector>

class QAudioBuffer;

namespace navplayer::audio {

class PcmTap;

class DspChain {
public:
    DspChain(BiquadEq* eq, PcmTap* tap);

    void setReplayGainDb(double db);
    void setMasterVolume(double linear);   // 0..1
    void setEqEnabled(bool e);

    /// Returns processed PCM as interleaved float32. Resizes `out` accordingly.
    /// Also computes channel count and sample rate.
    void process(const QAudioBuffer& in,
                 std::vector<float>* out,
                 int* channels, int* sampleRate);

private:
    BiquadEq* m_eq;
    PcmTap*   m_tap;

    double m_replayGainLin = 1.0;
    double m_volume        = 1.0;
};

} // namespace navplayer::audio
