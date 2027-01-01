#include "usb.h"
#include <LUFA/Drivers/USB/USB.h>
#include <string.h>
#include <util/atomic.h>

// Single-interface HID on the original KADE board. The descriptor data
// and strings are the wire identities of the two tested Loader profiles.
// Do not use these USB identifiers on unrelated hardware.
#define PAD_EP 0x81
#define KEY_EP 0x83
#define PAD_PACKET 64
#define KEY_PACKET 32

static const uint8_t pad_device[] PROGMEM = {
    18, DTYPE_Device, 0x10,0x01, 0,0,0, 64, 0xc4,0x10, 0xc0,0x82, 0,1, 1,2,0,1
};
static const uint8_t key_device[] PROGMEM = {
    18, DTYPE_Device, 0,2, 0,0,0, 32, 0xc0,0x16, 0x7e,0x04, 0,1, 1,2,0,1
};
static const uint8_t pad_hid[] PROGMEM = {
    0x05,1, 0x09,5, 0xa1,1,                                 // Game Pad
    0x15,0, 0x25,1, 0x35,0, 0x45,1, 0x75,1, 0x95,13,
    0x05,9, 0x19,1, 0x29,13, 0x81,2, 0x95,3, 0x81,1,         // buttons + padding
    0x05,1, 0x25,7, 0x46,0x3b,1, 0x75,4, 0x95,1, 0x65,0x14,
    0x09,0x39, 0x81,0x42, 0x65,0, 0x95,1, 0x81,1,            // hat, null = 8
    0x26,255,0, 0x46,255,0, 0x09,0x30, 0x09,0x31,
    0x09,0x32, 0x09,0x35, 0x75,8, 0x95,4, 0x81,2,            // X Y Z Rz
    0x06,0,255, 0x09,0x20, 0x09,0x21, 0x09,0x22, 0x09,0x23,
    0x09,0x24, 0x09,0x25, 0x09,0x26, 0x09,0x27, 0x09,0x28,
    0x09,0x29, 0x09,0x2a, 0x09,0x2b, 0x95,12, 0x81,2,        // legacy extra axes
    0x0a,0x21,0x26, 0x95,8, 0xb1,2, 0xc0                     // feature report
};
static const uint8_t key_hid[] PROGMEM = {
    0x05,1, 0x09,6, 0xa1,1,                                 // Keyboard
    0x05,7, 0x19,0xe0, 0x29,0xe7, 0x15,0, 0x25,1, 0x75,1, 0x95,8, 0x81,2,
    0x75,8, 0x95,1, 0x81,3,                                  // reserved
    0x05,8, 0x19,1, 0x29,5, 0x75,1, 0x95,5, 0x91,2, 0x75,3, 0x95,1, 0x91,3,
    0x05,7, 0x19,0, 0x29,255, 0x15,0, 0x25,255, 0x75,8, 0x95,30, 0x81,0, 0xc0
};
static const uint8_t pad_config[] PROGMEM = {
    9,DTYPE_Configuration,34,0,1,1,0,0x80,50,
    9,DTYPE_Interface,0,0,1,3,0,0,0,
    9,HID_DTYPE_HID,0x11,1,0,1,HID_DTYPE_Report,sizeof pad_hid,0,
    7,DTYPE_Endpoint,PAD_EP,3,PAD_PACKET,0,10
};
static const uint8_t key_config[] PROGMEM = {
    9,DTYPE_Configuration,34,0,1,1,0,0xc0,50,
    9,DTYPE_Interface,0,0,1,3,0,1,0,
    9,HID_DTYPE_HID,0x11,1,0,1,HID_DTYPE_Report,sizeof key_hid,0,
    7,DTYPE_Endpoint,KEY_EP,3,KEY_PACKET,0,1
};
static const USB_Descriptor_String_t PROGMEM language = USB_STRING_DESCRIPTOR_ARRAY(LANGUAGE_ID_ENG);
static const USB_Descriptor_String_t PROGMEM pad_vendor = USB_STRING_DESCRIPTOR(L"kadevice.com");
static const USB_Descriptor_String_t PROGMEM pad_product = USB_STRING_DESCRIPTOR(L"KADE - Kick Ass Dynamic Encoder");
static const USB_Descriptor_String_t PROGMEM key_vendor = USB_STRING_DESCRIPTOR(L"KADE");
static const USB_Descriptor_String_t PROGMEM key_product = USB_STRING_DESCRIPTOR(L"USB Keyboard Encoder");

static Mode current;
static uint8_t endpoint, length, idle_rate, leds;
static bool ready, sent;
static uint8_t last[KEYBOARD_LEN];
static uint16_t last_sent;
static const uint8_t *input;

uint16_t CALLBACK_USB_GetDescriptor(uint16_t value, uint16_t index, const void **address) {
    (void)index;
    bool pad = current == GAMEPAD;
    const uint8_t *config = pad ? pad_config : key_config;
    uint8_t number = (uint8_t)value;
    *address = NULL;
    switch (value >> 8) {
        case DTYPE_Device:
            *address = pad ? pad_device : key_device;
            return sizeof key_device;
        case DTYPE_Configuration:
            if (number != 0) return NO_DESCRIPTOR;
            *address = config;
            return sizeof key_config;
        case HID_DTYPE_HID:
            *address = config + 18;
            return 9;
        case HID_DTYPE_Report:
            *address = pad ? pad_hid : key_hid;
            return pad ? sizeof pad_hid : sizeof key_hid;
        case DTYPE_String:
            if (!number) *address = &language;
            else if (number == 1) *address = pad ? &pad_vendor : &key_vendor;
            else if (number == 2) *address = pad ? &pad_product : &key_product;
            else return NO_DESCRIPTOR;
            return pgm_read_byte(*address);
        default: return NO_DESCRIPTOR;
    }
}

void EVENT_USB_Device_ConfigurationChanged(void) {
    sent = false;
    idle_rate = 0;
    ready = USB_Device_ConfigurationNumber == 1 &&
        Endpoint_ConfigureEndpoint(endpoint, EP_TYPE_INTERRUPT,
                                   current == GAMEPAD ? PAD_PACKET : KEY_PACKET, 1);
}

static void reply(const void *bytes, uint8_t n) {
    Endpoint_ClearSETUP();
    Endpoint_Write_Control_Stream_LE(bytes, n);
    Endpoint_ClearOUT();
}

void EVENT_USB_Device_ControlRequest(void) {
    const uint8_t device_to_host = REQDIR_DEVICETOHOST | REQTYPE_CLASS | REQREC_INTERFACE;
    const uint8_t host_to_device = REQDIR_HOSTTODEVICE | REQTYPE_CLASS | REQREC_INTERFACE;
    if (USB_ControlRequest.wIndex != 0) return;
    uint16_t value = USB_ControlRequest.wValue;
    if (USB_ControlRequest.bmRequestType == device_to_host) {
        if (USB_ControlRequest.bRequest == HID_REQ_GetReport) {
            if (value == 0x0100) reply(input, length);
            else if (value == 0x0200 && current == KEYBOARD) reply(&leds, 1);
            else if (value == 0x0300 && current == GAMEPAD) {
                const uint8_t feature[8] = {0x21,0x26,1,7,0,0,0,0};
                reply(feature, sizeof feature);
            }
        } else if (USB_ControlRequest.bRequest == HID_REQ_GetIdle) {
            reply(&idle_rate, 1);
        }
    } else if (USB_ControlRequest.bmRequestType == host_to_device) {
        if (USB_ControlRequest.bRequest == HID_REQ_SetIdle && !USB_ControlRequest.wLength) {
            idle_rate = value >> 8;
            Endpoint_ClearSETUP();
            Endpoint_ClearStatusStage();
        } else if (USB_ControlRequest.bRequest == HID_REQ_SetReport &&
                   current == KEYBOARD && value == 0x0200 && USB_ControlRequest.wLength == 1) {
            Endpoint_ClearSETUP();
            Endpoint_Read_Control_Stream_LE(&leds, 1);
            Endpoint_ClearIN();
        }
    }
}

void usb_start(Mode mode) {
    current = mode;
    endpoint = mode == GAMEPAD ? PAD_EP : KEY_EP;
    length = mode == GAMEPAD ? GAMEPAD_LEN : KEYBOARD_LEN;
    ready = sent = false;
    idle_rate = leds = 0;
    USB_Init();
    USB_Device_CurrentlySelfPowered = mode == KEYBOARD;
}

void usb_poll(const uint8_t *report, uint16_t now) {
    input = report;
    USB_USBTask();
    if (!ready || USB_DeviceState != DEVICE_STATE_Configured) return;
    if (sent && current == KEYBOARD && !memcmp(last, report, length) &&
        (!idle_rate || (uint16_t)(now - last_sent) < 4u * idle_rate)) return;
    Endpoint_SelectEndpoint(endpoint);
    if (Endpoint_IsINReady()) {
        for (uint8_t i = 0; i < length; ++i) Endpoint_Write_8(report[i]);
        Endpoint_ClearIN();
        if (current == KEYBOARD) memcpy(last, report, length);
        last_sent = now;
        sent = true;
    }
}

void usb_stop(void) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        USB_Disable();
    }
    ready = false;
}
