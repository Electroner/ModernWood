#include "USBHID.h"

#if CONFIG_TINYUSB_HID_ENABLED

#include "USBHIDMediaKeys.h"

static const uint8_t report_descriptor[] = {
    TUD_HID_REPORT_DESC_CONSUMER(HID_REPORT_ID(HID_REPORT_ID_CONSUMER_CONTROL))
};

USBHIDMediaKeys::USBHIDMediaKeys() : hid()
{
    static bool initialized = false;
    if (!initialized)
    {
        initialized = true;
        hid.addDevice(this, sizeof(report_descriptor));
    }
}

uint16_t USBHIDMediaKeys::_onGetDescriptor(uint8_t *dst)
{
    memcpy(dst, report_descriptor, sizeof(report_descriptor));
    return sizeof(report_descriptor);
}

void USBHIDMediaKeys::begin()
{
    hid.begin();
}

void USBHIDMediaKeys::end()
{
}

bool USBHIDMediaKeys::send(uint16_t usage)
{
    return hid.SendReport(HID_REPORT_ID_CONSUMER_CONTROL, &usage, sizeof(usage));
}

size_t USBHIDMediaKeys::press(uint16_t usage)
{
    return send(usage);
}

size_t USBHIDMediaKeys::release()
{
    return send(0);
}

size_t USBHIDMediaKeys::write(uint16_t usage)
{
    size_t ret = press(usage);
    release();
    return ret;
}

#endif /* CONFIG_TINYUSB_HID_ENABLED */
