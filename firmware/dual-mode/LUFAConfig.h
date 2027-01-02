#pragma once
#define USB_DEVICE_ONLY
#define USE_FLASH_DESCRIPTORS
#define FIXED_NUM_CONFIGURATIONS 1
#define NO_INTERNAL_SERIAL
#define NO_DEVICE_REMOTE_WAKEUP
#define USE_STATIC_OPTIONS (USB_DEVICE_OPT_FULLSPEED | USB_OPT_REG_ENABLED | USB_OPT_AUTO_PLL)
// EP0 is deliberately dynamic. It is 32 bytes in keyboard mode and 64 in gamepad mode.
