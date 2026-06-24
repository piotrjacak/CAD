#pragma once

namespace objects {

// Per-surface trimming
struct TrimState {
    bool enabled = false;
    int side = 0;
    unsigned int tex = 0;
    uint32_t curveId = 0;
};

} // namespace objects
