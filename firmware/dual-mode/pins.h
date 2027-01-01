#pragma once
#include "controls.h"

// Inputs already inverted to active high. A1=PC2, A2..A8=PD0..6,
// A9..B6=PB0..7, B7..B10=PC7..4. HWB is PD7.
static inline uint32_t pin_bits(uint8_t b, uint8_t c, uint8_t d) {
    return ((c >> 2) & 1u) | ((d & 0x7fu) << 1) | ((uint32_t)b << 8)
        | ((c & 0x80u) ? BIT(16) : 0) | ((c & 0x40u) ? BIT(17) : 0)
        | ((c & 0x20u) ? BIT(18) : 0) | ((c & 0x10u) ? BIT(19) : 0)
        | ((d & 0x80u) ? HWB_BIT : 0);
}
