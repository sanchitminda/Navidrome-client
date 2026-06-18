// src/audio/ParametricEq.h
//
// Phase-2 parametric EQ. v1 keeps it as a thin extension of BiquadEq with
// per-band variable freq + Q. The base BiquadEq already supports custom
// freqs/Qs, so this class is mostly a settings holder with a different
// default band layout (4 bands across the spectrum).

#pragma once

#include "BiquadEq.h"
#include <vector>

namespace navplayer::audio {

class ParametricEq {
public:
    ParametricEq();

    void apply(BiquadEq& eq, int sampleRate) const;

    void setFreq(int band, double freq);
    void setQ(int band, double q);
    void setGainDb(int band, double db);

    int bands() const { return int(m_freqs.size()); }

private:
    std::vector<double> m_freqs;
    std::vector<double> m_qs;
    std::vector<double> m_gains;
};

} // namespace navplayer::audio
