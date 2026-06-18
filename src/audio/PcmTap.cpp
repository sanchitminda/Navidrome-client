// src/audio/PcmTap.cpp
#include "PcmTap.h"

#include <algorithm>
#include <cstring>

namespace navplayer::audio {

namespace {
inline std::size_t roundUpPow2(std::size_t x) {
    std::size_t v = 1;
    while (v < x) v <<= 1;
    return v;
}
} // anon

void PcmTap::configure(int channels, std::size_t frames) {
    m_channels        = channels;
    m_capacityFrames  = roundUpPow2(std::max<std::size_t>(frames, 1024));
    m_buf.assign(m_capacityFrames * std::size_t(channels), 0.0f);
    m_writeFrame.store(0, std::memory_order_relaxed);
}

void PcmTap::push(const float* in, std::size_t frames) {
    if (m_capacityFrames == 0) return;
    const std::size_t mask = m_capacityFrames - 1;
    std::size_t w = m_writeFrame.load(std::memory_order_relaxed);

    // We may wrap once.
    std::size_t first = std::min(frames, m_capacityFrames - (w & mask));
    std::memcpy(&m_buf[(w & mask) * m_channels], in,
                first * m_channels * sizeof(float));
    std::size_t rest = frames - first;
    if (rest)
        std::memcpy(&m_buf[0], in + first * m_channels,
                    rest * m_channels * sizeof(float));

    m_writeFrame.store(w + frames, std::memory_order_release);
}

std::size_t PcmTap::peekLatest(float* out, std::size_t frames) const {
    if (m_capacityFrames == 0) return 0;
    const std::size_t mask = m_capacityFrames - 1;
    const std::size_t w = m_writeFrame.load(std::memory_order_acquire);
    if (w == 0) return 0;
    const std::size_t take = std::min(frames, std::min<std::size_t>(w, m_capacityFrames));
    const std::size_t startFrame = (w - take) & mask;
    const std::size_t first = std::min(take, m_capacityFrames - startFrame);
    std::memcpy(out, &m_buf[startFrame * m_channels],
                first * m_channels * sizeof(float));
    if (take > first)
        std::memcpy(out + first * m_channels, &m_buf[0],
                    (take - first) * m_channels * sizeof(float));
    return take;
}

} // namespace navplayer::audio
