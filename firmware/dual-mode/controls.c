#include "controls.h"
#include <string.h>
#ifdef __AVR__
#  include <avr/pgmspace.h>
#  define MAP_STORAGE PROGMEM
#  define READ_BYTE(ptr) pgm_read_byte(ptr)
#else
#  define MAP_STORAGE
#  define READ_BYTE(ptr) (*(ptr))
#endif
#include "maps.h"  // generated from the two tested XML files

enum { BLOCKED, READY, TIMING, TAP_ONLY, BACK };
enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8 };

uint8_t mode_code(Mode mode) {
    return mode == KEYBOARD ? 0xA5 : 0x5A;
}

Mode saved_mode(uint8_t tag, uint8_t code) {
    return tag == MODE_TAG && code == mode_code(KEYBOARD) ? KEYBOARD : GAMEPAD;
}

// Sample once per millisecond. A bouncing switch never delays any other input.
uint32_t debounce_tick(Debounce *d, uint32_t raw) {
    uint32_t bit = 1;
    for (uint8_t i = 0; i <= PIN_COUNT; ++i, bit <<= 1) {
        if (!((raw ^ d->stable) & bit)) {
            d->changes[i] = 0;
        } else if (++d->changes[i] >= ((bit == HWB_BIT || bit == PAUSE_BIT) ? 5 : 3)) {
            d->stable ^= bit;
            d->changes[i] = 0;
        }
    }
    return d->stable;
}

void controls_reset(Controls *s) {
    // BLOCKED until the first released sample prevents another switch if Pause
    // stays down through a USB reconnect or is held when power is applied.
    memset(s, 0, sizeof *s);
}

static uint16_t elapsed(uint16_t now, uint16_t start) {
    return (uint16_t)(now - start);
}

bool controls_tick(Controls *s, uint32_t pins, uint16_t now) {
    const uint32_t changed = pins ^ s->pins;
    s->pins = pins;
    if (s->waiting_tap && elapsed(now, s->first_tap) > DOUBLE_MS) s->waiting_tap = false;
    if ((changed & HWB_BIT) && (pins & HWB_BIT)) {
        s->clean_tap = true;
        s->hwb_down = now;
    }
    // Counting only unchorded taps keeps two Shift+button presses from locking Shift.
    if (pins & ~HWB_BIT) {
        s->clean_tap = s->waiting_tap = false;
    } else if (s->clean_tap && elapsed(now, s->hwb_down) > DOUBLE_MS) {
        s->clean_tap = false;
    }
    if ((changed & HWB_BIT) && !(pins & HWB_BIT) && s->clean_tap) {
        if (s->waiting_tap) {
            s->locked = !s->locked;
            s->waiting_tap = false;
        } else {
            s->first_tap = now;
            s->waiting_tap = true;
        }
        s->clean_tap = false;
    }
    s->shifted = s->locked || (pins & HWB_BIT);
    // Choose each flipper's role on its own press. Releasing Shift first
    // must not fire a bumper or redirect a flipper that was already down.
    s->shifted_flippers &= pins;
    if (pins & HWB_BIT)
        s->shifted_flippers |= changed & pins & (LEFT_FLIPPER | RIGHT_FLIPPER);
    if (s->pulse && elapsed(now, s->pulse_start) >= PULSE_MS) s->pulse = false;

    if (!(pins & PAUSE_BIT)) {
        if (s->pause_state == TIMING || s->pause_state == TAP_ONLY) {
            // Delay Start/I until release so changing modes never also pauses.
            s->pulse = true;
            s->pulse_start = now;
        }
        s->pause_state = READY;
    } else if (s->pause_state != BLOCKED) {
        if (s->pause_state == READY) {
            s->pause_down = now;
            s->pause_state = TIMING;
            s->pulse = false;
        }
        // Keep Back active until Pause itself is released, in either release order.
        if (s->shifted) s->pause_state = BACK;
        if (s->pause_state == TIMING) {
            if (pins != PAUSE_BIT) {
                s->pause_state = TAP_ONLY;
            } else if (elapsed(now, s->pause_down) >= HOLD_MS) {
                s->pause_state = BLOCKED;
                return true;
            }
        }
    }
    return false;
}

static uint8_t axis(uint8_t d, uint8_t negative, uint8_t positive) {
    d &= negative | positive;
    return d == negative ? 0 : d == positive ? 255 : 128;
}

static uint8_t hat(uint8_t d) {
    if ((d & (LEFT | RIGHT)) == (LEFT | RIGHT)) d &= ~(LEFT | RIGHT);
    if ((d & (UP | DOWN)) == (UP | DOWN)) d &= ~(UP | DOWN);
    if (d & UP) return (d & LEFT) ? 7 : (d & RIGHT) ? 1 : 0;
    if (d & DOWN) return (d & LEFT) ? 5 : (d & RIGHT) ? 3 : 4;
    return (d & LEFT) ? 6 : (d & RIGHT) ? 2 : 8;
}

// Both report layouts match the original KADE USB descriptors, including
// the gamepad's vendor-defined pressure bytes and the 30 keyboard key slots.
void make_report(const Controls *s, Mode mode, uint8_t out[KEYBOARD_LEN]) {
    memset(out, 0, KEYBOARD_LEN);
    uint8_t next = 2, dpad = 0, left = 0, right = 0;
    uint32_t bit = 1;
    for (uint8_t i = 0; i < PIN_COUNT; ++i, bit <<= 1) {
        bool bank = s->shifted;
        if (bit == PAUSE_BIT) {
            if (!s->pulse && s->pause_state != BACK) continue;
            bank = s->pause_state == BACK;
        } else if (!(s->pins & bit)) {
            continue;
        }
        if (mode == GAMEPAD && (bit & (LEFT_FLIPPER | RIGHT_FLIPPER))) {
            if (s->shifted_flippers & bit) {
                // Classic table selector: left sends Rz+, right sends Z+.
                // With Shift Lock also active, left sends Rz- instead.
                if (bit == RIGHT_FLIPPER) right |= RIGHT;
                else right |= s->locked ? UP : DOWN;
                continue;
            }
            // Only Shift Lock selects the original right-stick assignments.
            bank = s->locked;
        }
        uint8_t fn = READ_BYTE(&maps[mode][bank][i]);
        if (!fn) continue;
        if (mode == KEYBOARD) {
            // KADE functions 1..36 correspond to HID A..Z, 1..9, 0.
            const uint8_t key = fn + 3;
            uint8_t j = 2;
            while (j < next && out[j] != key) ++j;
            if (j == next) out[next++] = key;
        } else if (fn <= 4) {
            dpad |= 1u << (fn - 1);
        } else if (fn <= 17) {
            uint8_t button = fn - 5;
            out[button / 8] |= 1u << (button % 8);
            if (button < 4) out[14 - button] = 255;
            else if (button < 8) out[11 + button] = 255;
        } else if (fn <= 21) {
            left |= 1u << (fn - 18);
        } else if (fn >= 31 && fn <= 34) {
            right |= 1u << (fn - 31);
        }
    }
    if (mode == GAMEPAD) {
        out[2] = hat(dpad);
        out[3] = axis(left, LEFT, RIGHT);
        out[4] = axis(left, UP, DOWN);
        out[5] = axis(right, LEFT, RIGHT);
        out[6] = axis(right, UP, DOWN);
    }
}
