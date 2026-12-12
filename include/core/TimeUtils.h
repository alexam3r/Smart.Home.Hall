#pragma once

#include <cstdint>

namespace argon {

// Безопасная разность 64-битных меток времени в миллисекундах без underflow.
inline uint64_t elapsedMs(uint64_t now, uint64_t since) {
    return now >= since ? (now - since) : 0ULL;
}

}  // namespace argon
