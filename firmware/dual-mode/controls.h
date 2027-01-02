#pragma once

#include <stdbool.h>
#include <stdint.h>

// A1..A10 = bits 0..9, B1..B10 = bits 10..19. Set means pressed.
#define BIT(n) (UINT32_C(1) << (n))
#define PAUSE_BIT BIT(11)
#define HWB_BIT BIT(20)
#define PIN_COUNT 20
#define HOLD_MS 3000
#define DOUBLE_MS 350
#define PULSE_MS 60
#define GAMEPAD_LEN 19
#define KEYBOARD_LEN 32

#define LEFT_FLIPPER BIT(9)    // A10
#define RIGHT_FLIPPER BIT(19)  // B10

typedef enum { GAMEPAD = 0, KEYBOARD = 1 } Mode;

typedef struct {
    uint32_t stable;
    uint8_t changes[PIN_COUNT + 1];
} Debounce;

typedef struct {
    uint32_t pins;
    uint32_t shifted_flippers;
    uint16_t hwb_down, first_tap, pause_down, pulse_start;
    bool locked, clean_tap, waiting_tap, shifted, pulse;
    uint8_t pause_state;
} Controls;

uint32_t debounce_tick(Debounce *state, uint32_t sample);
void controls_reset(Controls *s);
// Returns true exactly once per deliberate unshifted long press.
bool controls_tick(Controls *s, uint32_t pins, uint16_t now);
void make_report(const Controls *s, Mode mode, uint8_t out[KEYBOARD_LEN]);
uint8_t mode_code(Mode mode);
Mode saved_mode(uint8_t tag, uint8_t code);
#define MODE_TAG 0xD6
