#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "controls.h"
#include "pins.h"

#define A1 BIT(0)
#define A6 BIT(5)
#define A9 BIT(8)
#define A10 BIT(9)
#define B1 BIT(10)
#define B3 BIT(12)
#define B9 BIT(18)
#define B10 BIT(19)
#define P PAUSE_BIT
#define H HWB_BIT

static Controls pad;
static uint8_t data[KEYBOARD_LEN];
static const uint8_t neutral[KEYBOARD_LEN] = {0,0,8,128,128,128,128};

static void sample(uint32_t pins, uint16_t now) {
    bool change = controls_tick(&pad, pins, now);
    assert(!change);
}

static void begin(void) {
    controls_reset(&pad);
    sample(0, 0);
}

static void gamepad(void) { make_report(&pad, GAMEPAD, data); }

static void verify_pin_map(void) {
    static const uint32_t d[] = {BIT(1),BIT(2),BIT(3),BIT(4),BIT(5),BIT(6),BIT(7),H};
    static const uint32_t c[] = {0,0,A1,0,B10,B9,BIT(17),BIT(16)};
    for (unsigned i=0; i<8; ++i) {
        const uint8_t pin = (uint8_t)(1u << i);
        assert(pin_bits(pin,0,0)==BIT(i+8));
        assert(pin_bits(0,pin,0)==c[i]);
        assert(pin_bits(0,0,pin)==d[i]);
    }
    assert(pin_bits(255,255,255)==BIT(21)-1);
    puts("PASS: physical port and bit assignments");
}

static void verify_keyboard(void) {
    // HID codes for saved A1-A10, B1-B10, independent of generated maps.h.
    static const uint8_t usage[20]={4,5,6,8,8,9,10,11,9,24,22,12,37,34,18,19,20,21,7,35};
    for (unsigned layer=0; layer<2; ++layer) {
        for (unsigned i=0; i<20; ++i) {
            uint8_t expected[KEYBOARD_LEN]={0};
            const uint32_t shift = layer ? H : 0;
            begin();
            sample(shift, 10);
            sample(shift|BIT(i), 20);
            if (BIT(i)==P && !layer) sample(0, 80);
            make_report(&pad, KEYBOARD, data);
            expected[2] = layer && BIT(i)==B3 ? 34 : usage[i];
            assert(!memcmp(data,expected,sizeof data));
        }
    }
    begin();
    sample(A10|B10|A9|A6|B3, 5);
    make_report(&pad, KEYBOARD, data);
    assert(data[2]==9 && data[3]==24 && data[4]==37 && data[5]==35 && data[6]==0);
    puts("PASS: all 40 keyboard assignments, simultaneous keys and duplicate suppression");
}

static void verify_gamepad(void) {
    // Known results from the cabinet's Windows button test.
    const struct {uint32_t pins; unsigned offset; uint8_t val;} cases[]={
        {A1,4,0},{B1,4,255},{A6,3,0},{A9,3,0},{B9,3,255},
        {H|A1,2,0},{H|B1,2,4},{H|A6,2,6},{H|A9,2,6},{H|B9,2,2},
        {H|A10,6,255},{H|B10,5,255},
        {H|A1|B9,2,1},{H|B9|B1,2,3},{H|A6|B1,2,5},{H|A1|A6,2,7},
        {A6|B9,3,128},{H|B9|A6,2,8},{H|B1|A1,2,8}
    };
    for (unsigned i=0; i<sizeof cases/sizeof cases[0]; ++i) {
        uint8_t expected[KEYBOARD_LEN];
        memcpy(expected,neutral,sizeof expected);
        begin();
        sample(cases[i].pins, 10);
        gamepad();
        expected[cases[i].offset]=cases[i].val;
        assert(!memcmp(data,expected,sizeof data));
    }
    begin();
    sample(A10|B10|B3, 20);
    gamepad();
    assert(data[0]==0xc1 && !data[1] && data[14]==255 && data[17]==255 && data[18]==255);
    sample(H|B3, 40);
    gamepad();
    assert(data[0]==8 && data[11]==255 && !data[14]);
    sample(0, 90);
    gamepad();
    assert(!memcmp(data,neutral,sizeof data));
    puts("PASS: both flippers, both launch actions, both stick mappings, D-pad and neutral");
}

static void check_shifted_flippers(uint8_t mask) {
    uint8_t expected[KEYBOARD_LEN];
    memcpy(expected, neutral, sizeof expected);
    if (mask & 1) expected[6] = pad.locked ? 0 : 255;
    if (mask & 2) expected[5] = 255;
    gamepad();
    assert(!memcmp(data, expected, sizeof data));
}

static void verify_shifted_flippers(void) {
    begin();
    sample(H, 10); check_shifted_flippers(0);
    sample(H|A10, 20); check_shifted_flippers(1);
    sample(H|A10|B10, 30); check_shifted_flippers(3);
    sample(A10|B10, 40); check_shifted_flippers(3);
    sample(B10, 50); check_shifted_flippers(2);
    sample(0, 60); check_shifted_flippers(0);
    // A held bumper stays down while the other flipper moves an axis.
    sample(A10, 70);
    sample(A10|H|B10, 80);
    gamepad();
    assert(data[0] == 64 && data[17] == 255 && data[6] == 128);
    assert(data[5] == 255);
    sample(H|B10, 90); check_shifted_flippers(2);
    sample(H, 100); check_shifted_flippers(0);
    sample(H|A10, 110); check_shifted_flippers(1);
    sample(H, 120); check_shifted_flippers(0);
    sample(0, 130);
    assert(!pad.locked && !pad.waiting_tap);

    sample(H, 160); sample(0, 200); sample(H, 260); sample(0, 300);
    assert(pad.locked);
    sample(A10, 310); gamepad();
    assert(data[5] == 0 && !data[0] && !data[1] && !data[7] && !data[8]);
    sample(A10|B10, 320); check_shifted_flippers(0);
    sample(B10, 330); gamepad();
    assert(data[5] == 255 && !data[0] && !data[1] && !data[7] && !data[8]);
    sample(H|B10, 340); gamepad();
    assert(data[5] == 255 && !data[1] && !data[8]);
    sample(0, 350);
    // While locked, holding Shift before pressing left selects Rz-.
    sample(H, 355);
    sample(H|A10, 360); gamepad();
    assert(data[5] == 128 && data[6] == 0);
    sample(H|A10|B10, 365); check_shifted_flippers(3);
    sample(A10, 370); check_shifted_flippers(1);
    sample(0, 375); check_shifted_flippers(0);
    // Pressing Shift after left must leave the original locked Z- in place.
    sample(A10, 380); sample(A10|H, 385); gamepad();
    assert(data[5] == 0 && data[6] == 128);
    sample(0, 390); check_shifted_flippers(0);
    assert(pad.locked);
    sample(H, 410); sample(0, 450); sample(H, 500); sample(0, 550);
    assert(!pad.locked);
    sample(A10|B10, 560); gamepad();
    assert(data[0] == 192 && !data[1] && data[5] == 128 && !data[7] && !data[8]);
    sample(0, 570); check_shifted_flippers(0);
    puts("PASS: shifted flippers, independent release order, bumper overlap and locked steering");
}

static void verify_pause(void) {
    begin();
    sample(P, 1);
    sample(P, 100);
    gamepad();
    assert(!memcmp(data,neutral,sizeof data));
    sample(0, 101);
    gamepad();
    assert(data[1]==8 && !data[0]); // button 12
    make_report(&pad, KEYBOARD, data);
    assert(data[2]==12); // I
    sample(0, 101+PULSE_MS);
    gamepad();
    assert(!memcmp(data,neutral,sizeof data));

    begin();
    sample(H, 12);
    sample(H|P, 30);
    sample(H|P, 4000);
    gamepad();
    assert(data[0]==2 && data[1]==0); // Back
    sample(P, 4010);
    gamepad();
    assert(data[0]==2 && data[1]==0);
    sample(0, 4020);
    gamepad();
    assert(!memcmp(data,neutral,sizeof data));

    begin();
    sample(P, 15);
    sample(A10|P, 400);
    sample(P, 5000);
    sample(0, 5010);
    gamepad();
    assert(data[1]==8); // another input disarms the long hold

    begin();
    sample(P, 65000);
    sample(P, (65000UL+HOLD_MS-1) & 0xffffu);
    assert(controls_tick(&pad,P,(65000UL+HOLD_MS) & 0xffffu));
    sample(P,5000);
    controls_reset(&pad);
    sample(P,6000);
    sample(P,12000);
    sample(0,12010);
    gamepad();
    assert(!memcmp(data,neutral,sizeof data));
    sample(P,12020);
    assert(controls_tick(&pad,P,12020+HOLD_MS));
    puts("PASS: Pause pulse, Back, chord safety, timer wrap, hold threshold, reconnect and re-arm");
}

static void verify_shift(void) {
    begin();
    sample(H,20); sample(0,80);
    sample(H,160); sample(0,210);
    assert(pad.locked && pad.shifted);
    sample(B3,215);
    gamepad();
    assert(data[0]==8);
    sample(P,300); sample(P,3600);
    gamepad();
    assert(data[0]==2);
    sample(0,3700);
    sample(H,3800); sample(0,3830); sample(H,3920); sample(0,3980);
    assert(!pad.locked && !pad.shifted);
    for (uint16_t t=4000; t<4600; t+=150) {
        sample(H,t); sample(H|P,t+15); sample(H,t+60); sample(0,t+75);
        assert(!pad.locked);
    }
    sample(H,5000); sample(0,5050); sample(H,5600); sample(0,5620);
    assert(!pad.locked);
    puts("PASS: double-tap lock/unlock, shifted Back, repeated chords and slow taps");
}

static void verify_debounce(void) {
    Debounce d={0};
    assert(!debounce_tick(&d,H|A10));
    assert(!debounce_tick(&d,0));
    for (int i=1; i<=5; ++i) {
        uint32_t expect=(i>=3 ? A10 : 0)|(i>=5 ? H : 0);
        assert(debounce_tick(&d,H|A10)==expect);
    }
    for (int i=0; i<5; ++i) debounce_tick(&d,0);
    assert(!d.stable);
    puts("PASS: per-switch debounce and release");
}

int main(void) {
    verify_pin_map();
    verify_keyboard();
    verify_gamepad();
    verify_shifted_flippers();
    verify_pause();
    verify_shift();
    verify_debounce();
    assert(saved_mode(255,255)==GAMEPAD);
    assert(saved_mode(MODE_TAG,0)==GAMEPAD);
    assert(saved_mode(0,mode_code(KEYBOARD))==GAMEPAD);
    assert(saved_mode(MODE_TAG,mode_code(KEYBOARD))==KEYBOARD);
    assert(saved_mode(MODE_TAG,mode_code(GAMEPAD))==GAMEPAD);
    puts("PASS: initial, invalid and remembered modes");
    return 0;
}
