// src/audio/PcmTap.h
//
// Lock-free single-producer single-consumer ring buffer of float32 samples.
// Producer = audio thread (DspChain). Consumer = GUI thread (FftAnalyzer).
// Drops samples (advances the read head) on overrun rather than blocking —
// missing one update on the visualizer is fine; missing audio frames is not.

#pragma once

#include <atomic>
#include <vector>
#include <cstddef>

namespace navplayer::audio {

class PcmTap {
public:
    /// `frames` is power-of-two, totalling `frames * channels` floats.
    void configure(int channels, std::size_t frames);

    void push(const float* interleaved, std::size_t frames);

    /// Pulls the most recent `frames` interleaved samples without removing
    /// them. Returns the number actually copied (may be less than requested
    /// during start-up).
    std::size_t peekLatest(float* out, std::size_t frames) const;

    int  channels() const { return m_channels; }
    std::size_t capacityFrames() const { return m_capacityFrames; }

private:
    int                       m_channels = 2;
    std::size_t               m_capacityFrames = 0;
    std::vector<float>        m_buf;
    std::atomic<std::size_t>  m_writeFrame { 0 };
};

} // namespace navplayer::audio
