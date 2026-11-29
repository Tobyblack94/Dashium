#pragma once
#include <chrono>
#include <vector>
#include <cstdint>

// Rolling frame statistics shared between the hooks and the overlay.
namespace dashium {

struct FrameStats {
    // Counted by the texture atlas hook, reset once per frame.
    uint32_t pendingBatches = 0;
    uint32_t pendingQuads = 0;

    // Values from the last finished frame.
    uint32_t batches = 0;
    uint32_t quads = 0;

    std::vector<float> frameTimesMs;   // ring buffer, newest overwrites oldest
    size_t ringPos = 0;
    static constexpr size_t kWindow = 300;

    std::chrono::steady_clock::time_point lastFrame{};
    bool haveLast = false;

    // Call once per frame, before the frame's drawing starts.
    void beginFrame();

    float averageFps() const;
    float onePercentLowFps() const;
};

FrameStats& stats();

}
