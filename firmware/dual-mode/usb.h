#pragma once
#include "controls.h"

void usb_start(Mode mode);
void usb_poll(const uint8_t *report, uint16_t now);
void usb_stop(void);
