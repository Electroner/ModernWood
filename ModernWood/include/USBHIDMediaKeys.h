#pragma once
#include "USBHID.h"
#if CONFIG_TINYUSB_HID_ENABLED

// USB HID "Consumer Control" device (multimedia keys: play/pause, volume, etc.)
// It is registered in the same composite HID interface as the keyboard, so it
// MUST be constructed before USB.begin() is called.
//
// Each report carries a single 16-bit usage of the Consumer page (0x0C).
class USBHIDMediaKeys : public USBHIDDevice
{
private:
    USBHID hid;
    bool send(uint16_t usage);

public:
    USBHIDMediaKeys(void);
    void begin(void);
    void end(void);
    size_t press(uint16_t usage);
    size_t release(void);
    size_t write(uint16_t usage);

    // internal use
    uint16_t _onGetDescriptor(uint8_t *buffer);
};

#endif
