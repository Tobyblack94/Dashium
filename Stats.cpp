#include "Stats.hpp"
#include <algorithm>
#include <numeric>

namespace dashium {

FrameStats& stats() {
    static FrameStats s;
    return s;
}

void FrameStats::beginFrame() {
    auto now = std::chrono::steady_clock::now();

    // Whatever was counted since the last call belongs to the previous frame.
    batches = pendingBatches;
    quads = pendingQuads;
    pendingBatches = 0;
    pendingQuads = 0;

    if (haveLast) {
        float ms = std::chrono::duration<float, std::milli>(now - lastFrame).count();
        if (frameTimesMs.size() < kWindow) {
            frameTimesMs.push_back(ms);
        } else {
            frameTimesMs[ringPos] = ms;
            ringPos = (ringPos + 1) % kWindow;
        }
    }
    lastFrame = now;
    haveLast = true;
}

float FrameStats::averageFps() const {
    if (frameTimesMs.empty()) return 0.f;
    float total = std::accumulate(frameTimesMs.begin(), frameTimesMs.end(), 0.f);
    if (total <= 0.f) return 0.f;
    return 1000.f * frameTimesMs.size() / total;
}

float FrameStats::onePercentLowFps() const {
    if (frameTimesMs.size() < 20) return 0.f;
    std::vector<float> sorted = frameTimesMs;
    size_t idx = static_cast<size_t>(sorted.size() * 0.99);
    if (idx >= sorted.size()) idx = sorted.size() - 1;
    std::nth_element(sorted.begin(), sorted.begin() + idx, sorted.end());
    float worstMs = sorted[idx];
    return worstMs > 0.f ? 1000.f / worstMs : 0.f;
}

}
