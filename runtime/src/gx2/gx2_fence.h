#pragma once

#include "gx2_cmd.h"

#include <algorithm>
#include <cstdint>

namespace gx2 {

// The highest fence payload in a command batch; unchanged when the batch has no fence.
inline uint64_t max_fence_payload(const uint32_t* words, uint32_t count) {
    uint64_t done = 0;
    for (uint32_t i = 0; i < count;) {
        const uint32_t hdr = words[i];
        const Op op = static_cast<Op>(hdr & 0xFFu);
        const uint32_t n = hdr >> 8;
        if (op >= OP_COUNT || i + 1 + n > count) break;
        if (op == OP_FENCE && n) done = std::max<uint64_t>(done, words[i + 1]);
        i += 1 + n;
    }
    return done;
}

}  // namespace gx2