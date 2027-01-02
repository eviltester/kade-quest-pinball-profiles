#include "controls.h"
#include "pins.h"
#include "usb.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/power.h>
#include <avr/wdt.h>
#include <avr/eeprom.h>
#include <util/atomic.h>

#if !defined(__AVR_ATmega32U2__) || F_CPU != 16000000UL
#error This build is for a 16 MHz ATmega32U2 only.
#endif

// The two bytes at the end of EEPROM are well away from KADE Loader's
// mapping data at the start. Never write during ordinary play.
#define MODE_ADDR ((uint8_t *)E2END)
#define TAG_ADDR ((uint8_t *)(E2END - 1))
static volatile uint16_t ticks;
static Debounce buttons;
static Controls controls;
static uint8_t report[KEYBOARD_LEN];

ISR(TIMER0_COMPA_vect) { ++ticks; }

static uint16_t millis(void) {
    uint16_t ms;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { ms = ticks; }
    return ms;
}

static uint32_t read_pins(void) {
    return pin_bits((uint8_t)~PINB, (uint8_t)~PINC, (uint8_t)~PIND);
}

static void setup(void) {
    MCUSR &= ~(1 << WDRF);
    wdt_disable();
    clock_prescale_set(clock_div_1);
    // Even the two shared LED pins are inputs. Never drive a closed switch.
    DDRB = DDRD = 0;
    DDRC &= (uint8_t)~0xf4;
    PORTB = PORTD = 0xff;
    PORTC |= 0xf4;
    // One tick per ms, independent of the USB host and USB suspend.
    TCCR0B = 0;
    TCCR0A = (1 << WGM01);
    TCNT0 = 0;
    OCR0A = 249;
    TIFR0 = (1 << OCF0A);
    TIMSK0 = (1 << OCIE0A);
    TCCR0B = (1 << CS01) | (1 << CS00);
}

static void start_mode(Mode mode) {
    controls_reset(&controls);
    buttons.stable = read_pins();
    make_report(&controls, mode, report);
    usb_start(mode);
}

static void change_mode(Mode *mode) {
    // Allow several polls with everything released before USB disconnects.
    controls_reset(&controls);
    make_report(&controls, *mode, report);
    uint16_t start = millis();
    while ((uint16_t)(millis() - start) < 40) usb_poll(report, millis());
    usb_stop();
    *mode = *mode == GAMEPAD ? KEYBOARD : GAMEPAD;
    eeprom_update_byte(MODE_ADDR, mode_code(*mode));
    eeprom_update_byte(TAG_ADDR, MODE_TAG);
    eeprom_busy_wait();
    start = millis();
    while ((uint16_t)(millis() - start) < 650) { }
    buttons = (Debounce){0};
    start_mode(*mode);
}

int main(void) {
    setup();
    Mode mode = saved_mode(eeprom_read_byte(TAG_ADDR), eeprom_read_byte(MODE_ADDR));
    start_mode(mode);
    sei();
    uint16_t previous = millis();
    for (;;) {
        uint16_t now = millis();
        if (now != previous) {
            previous = now;
            uint32_t raw = read_pins();
            uint32_t pins = debounce_tick(&buttons, raw);
            // Flippers settle in 3 ms, HWB in 5. On a simultaneous press
            // wait for HWB before classifying new gamepad flippers only.
            if (mode == GAMEPAD && (raw & HWB_BIT) && !(pins & HWB_BIT))
                pins &= ~(~controls.pins & (LEFT_FLIPPER | RIGHT_FLIPPER));
            if (controls_tick(&controls, pins, now)) {
                change_mode(&mode);
                previous = millis();
                continue;
            }
            make_report(&controls, mode, report);
        }
        usb_poll(report, now);
    }
}
