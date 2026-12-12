#include "core/Cie1931.h"

#include <cmath>

#include "core/Cie1931Table.h"

#ifdef ARDUINO
#define ARGON_READ_WORD(p) pgm_read_word(p)
#else
#define ARGON_READ_WORD(p) (*(p))
#endif

uint16_t cie1931(uint8_t percent) {
    if (percent > 100) {
        percent = 100;
    }
    return static_cast<uint16_t>(ARGON_READ_WORD(&kCieLut[percent]));
}

uint16_t cie1931Interpolated(float percent) {
    if (!std::isfinite(percent) || percent <= 0.0f) {
        return 0;
    }
    if (percent >= 100.0f) {
        return 1023;
    }

    const uint8_t lo = static_cast<uint8_t>(percent);
    if (lo >= 100) {
        return 1023;
    }

    const float frac = percent - static_cast<float>(lo);
    const uint16_t v0 = cie1931(lo);
    const uint16_t v1 = cie1931(static_cast<uint8_t>(lo + 1u));
    const float interp = static_cast<float>(v0) + static_cast<float>(v1 - v0) * frac;
    return static_cast<uint16_t>(std::lround(interp));
}
