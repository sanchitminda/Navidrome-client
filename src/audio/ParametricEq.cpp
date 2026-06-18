// src/audio/ParametricEq.cpp
#include "ParametricEq.h"

namespace navplayer::audio {

ParametricEq::ParametricEq()
    : m_freqs{ 80.0, 400.0, 2500.0, 8000.0 }
    , m_qs{    0.7,   1.0,    1.0,    0.7 }
    , m_gains{ 0.0,   0.0,    0.0,    0.0 } {}

void ParametricEq::apply(BiquadEq& eq, int sampleRate) const {
    eq.configure(sampleRate, m_freqs);
    eq.setQs(m_qs);
    eq.setGainsDb(m_gains);
}

void ParametricEq::setFreq(int b, double v)   { if (b<bands()) m_freqs[b] = v; }
void ParametricEq::setQ(int b, double v)      { if (b<bands()) m_qs[b]    = v; }
void ParametricEq::setGainDb(int b, double v) { if (b<bands()) m_gains[b] = v; }

} // namespace navplayer::audio
