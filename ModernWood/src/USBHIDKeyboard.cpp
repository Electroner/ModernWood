/*
  Keyboard.cpp

  Copyright (c) 2015, Arduino LLC
  Original code (pre-library): Copyright (c) 2011, Peter Barrett

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
*/
#include "USBHID.h"

#if CONFIG_TINYUSB_HID_ENABLED

#include "USBHIDKeyboard.h"

ESP_EVENT_DEFINE_BASE(ARDUINO_USB_HID_KEYBOARD_EVENTS);
esp_err_t arduino_usb_event_post(esp_event_base_t event_base, int32_t event_id, void *event_data, size_t event_data_size, TickType_t ticks_to_wait);
esp_err_t arduino_usb_event_handler_register_with(esp_event_base_t event_base, int32_t event_id, esp_event_handler_t event_handler, void *event_handler_arg);

// NKRO keyboard: 8 modifier bits + 128 key bits (usages 0x00-0x7F) + LEDs output report
static const uint8_t report_descriptor[] = {
    0x05, 0x01,                         // Usage Page (Generic Desktop)
    0x09, 0x06,                         // Usage (Keyboard)
    0xA1, 0x01,                         // Collection (Application)
    0x85, HID_REPORT_ID_KEYBOARD,       //   Report ID
    0x05, 0x07,                         //   Usage Page (Keyboard/Keypad)
    0x19, 0xE0,                         //   Usage Minimum (Left Control)
    0x29, 0xE7,                         //   Usage Maximum (Right GUI)
    0x15, 0x00,                         //   Logical Minimum (0)
    0x25, 0x01,                         //   Logical Maximum (1)
    0x75, 0x01,                         //   Report Size (1)
    0x95, 0x08,                         //   Report Count (8)
    0x81, 0x02,                         //   Input (Data, Variable, Absolute) ; modifiers
    0x19, 0x00,                         //   Usage Minimum (0)
    0x29, NKRO_KEY_BYTES * 8 - 1,       //   Usage Maximum (127)
    0x95, NKRO_KEY_BYTES * 8,           //   Report Count (128)
    0x81, 0x02,                         //   Input (Data, Variable, Absolute) ; key bitmap
    0x05, 0x08,                         //   Usage Page (LEDs)
    0x19, 0x01,                         //   Usage Minimum (Num Lock)
    0x29, 0x05,                         //   Usage Maximum (Kana)
    0x95, 0x05,                         //   Report Count (5)
    0x91, 0x02,                         //   Output (Data, Variable, Absolute) ; LEDs
    0x75, 0x03,                         //   Report Size (3)
    0x95, 0x01,                         //   Report Count (1)
    0x91, 0x01,                         //   Output (Constant) ; padding
    0xC0                                // End Collection
};

USBHIDKeyboard::USBHIDKeyboard(): hid(){
    memset(&_keyReport, 0, sizeof(_keyReport));
    static bool initialized = false;
    if(!initialized){
        initialized = true;
        hid.addDevice(this, sizeof(report_descriptor));
    }
}

uint16_t USBHIDKeyboard::_onGetDescriptor(uint8_t* dst){
    memcpy(dst, report_descriptor, sizeof(report_descriptor));
    return sizeof(report_descriptor);
}

void USBHIDKeyboard::begin(){
    hid.begin();
}

void USBHIDKeyboard::end(){
}

void USBHIDKeyboard::onEvent(esp_event_handler_t callback){
    onEvent(ARDUINO_USB_HID_KEYBOARD_ANY_EVENT, callback);
}
void USBHIDKeyboard::onEvent(arduino_usb_hid_keyboard_event_t event, esp_event_handler_t callback){
    arduino_usb_event_handler_register_with(ARDUINO_USB_HID_KEYBOARD_EVENTS, event, callback, this);
}

void USBHIDKeyboard::_onOutput(uint8_t report_id, const uint8_t* buffer, uint16_t len){
    if(report_id == HID_REPORT_ID_KEYBOARD){
        arduino_usb_hid_keyboard_event_data_t p;
        p.leds = buffer[0];
        _leds = buffer[0];
        arduino_usb_event_post(ARDUINO_USB_HID_KEYBOARD_EVENTS, ARDUINO_USB_HID_KEYBOARD_LED_EVENT, &p, sizeof(arduino_usb_hid_keyboard_event_data_t), portMAX_DELAY);
    }
}

void USBHIDKeyboard::sendNkroReport()
{
    hid.SendReport(HID_REPORT_ID_KEYBOARD, &_keyReport, sizeof(_keyReport));
}

// Sets/clears the bit of a key usage. Returns false if the usage does not fit in the bitmap
bool USBHIDKeyboard::setKey(uint8_t usage, bool pressed)
{
    if (usage == 0 || usage >= NKRO_KEY_BYTES * 8) {
        return false;
    }
    if (pressed) {
        _keyReport.keys[usage / 8] |= (1 << (usage % 8));
    } else {
        _keyReport.keys[usage / 8] &= ~(1 << (usage % 8));
    }
    return true;
}

// Classic 6 keys report, kept for compatibility: it is converted to the NKRO report
void USBHIDKeyboard::sendReport(KeyReport* keys)
{
    memset(&_keyReport, 0, sizeof(_keyReport));
    _keyReport.modifiers = keys->modifiers;
    for (int i = 0; i < 6; i++) {
        setKey(keys->keys[i], true);
    }
    sendNkroReport();
}

#define SHIFT 0x80
const uint8_t _asciimap[128] =
{
    0x00,          // NUL
    0x00,          // SOH
    0x00,          // STX
    0x00,          // ETX
    0x00,          // EOT
    0x00,          // ENQ
    0x00,          // ACK  
    0x00,          // BEL
    0x2a,          // BS   Backspace
    0x2b,          // TAB  Tab
    0x28,          // LF   Enter
    0x00,          // VT 
    0x00,          // FF 
    0x00,          // CR 
    0x00,          // SO 
    0x00,          // SI 
    0x00,          // DEL
    0x00,          // DC1
    0x00,          // DC2
    0x00,          // DC3
    0x00,          // DC4
    0x00,          // NAK
    0x00,          // SYN
    0x00,          // ETB
    0x00,          // CAN
    0x00,          // EM 
    0x00,          // SUB
    0x00,          // ESC
    0x00,          // FS 
    0x00,          // GS 
    0x00,          // RS 
    0x00,          // US 

    0x2c,          //  ' '
    0x1e|SHIFT,    // !
    0x34|SHIFT,    // "
    0x20|SHIFT,    // #
    0x21|SHIFT,    // $
    0x22|SHIFT,    // %
    0x24|SHIFT,    // &
    0x34,          // '
    0x26|SHIFT,    // (
    0x27|SHIFT,    // )
    0x25|SHIFT,    // *
    0x2e|SHIFT,    // +
    0x36,          // ,
    0x2d,          // -
    0x37,          // .
    0x38,          // /
    0x27,          // 0
    0x1e,          // 1
    0x1f,          // 2
    0x20,          // 3
    0x21,          // 4
    0x22,          // 5
    0x23,          // 6
    0x24,          // 7
    0x25,          // 8
    0x26,          // 9
    0x33|SHIFT,    // :
    0x33,          // ;
    0x36|SHIFT,    // <
    0x2e,          // =
    0x37|SHIFT,    // >
    0x38|SHIFT,    // ?
    0x1f|SHIFT,    // @
    0x04|SHIFT,    // A
    0x05|SHIFT,    // B
    0x06|SHIFT,    // C
    0x07|SHIFT,    // D
    0x08|SHIFT,    // E
    0x09|SHIFT,    // F
    0x0a|SHIFT,    // G
    0x0b|SHIFT,    // H
    0x0c|SHIFT,    // I
    0x0d|SHIFT,    // J
    0x0e|SHIFT,    // K
    0x0f|SHIFT,    // L
    0x10|SHIFT,    // M
    0x11|SHIFT,    // N
    0x12|SHIFT,    // O
    0x13|SHIFT,    // P
    0x14|SHIFT,    // Q
    0x15|SHIFT,    // R
    0x16|SHIFT,    // S
    0x17|SHIFT,    // T
    0x18|SHIFT,    // U
    0x19|SHIFT,    // V
    0x1a|SHIFT,    // W
    0x1b|SHIFT,    // X
    0x1c|SHIFT,    // Y
    0x1d|SHIFT,    // Z
    0x2f,          // [
    0x31,          // bslash
    0x30,          // ]
    0x23|SHIFT,    // ^
    0x2d|SHIFT,    // _
    0x35,          // `
    0x04,          // a
    0x05,          // b
    0x06,          // c
    0x07,          // d
    0x08,          // e
    0x09,          // f
    0x0a,          // g
    0x0b,          // h
    0x0c,          // i
    0x0d,          // j
    0x0e,          // k
    0x0f,          // l
    0x10,          // m
    0x11,          // n
    0x12,          // o
    0x13,          // p
    0x14,          // q
    0x15,          // r
    0x16,          // s
    0x17,          // t
    0x18,          // u
    0x19,          // v
    0x1a,          // w
    0x1b,          // x
    0x1c,          // y
    0x1d,          // z
    0x2f|SHIFT,    // {
    0x31|SHIFT,    // |
    0x30|SHIFT,    // }
    0x35|SHIFT,    // ~
    0              // DEL
};

#define SHIFT 0x80
#define ALT_GR 0xc0
#define ISO_KEY 0x64
#define ISO_REPLACEMENT 0x32

size_t USBHIDKeyboard::pressRaw(uint8_t k)
{
    if (k >= 0xE0 && k < 0xE8) {
        // it's a modifier key
        _keyReport.modifiers |= (1<<(k-0xE0));
    } else if (!setKey(k, true)) {
        //not a modifier and not a key
        return 0;
    }
    sendNkroReport();
    return 1;
}

size_t USBHIDKeyboard::releaseRaw(uint8_t k)
{
    if (k >= 0xE0 && k < 0xE8) {
        // it's a modifier key
        _keyReport.modifiers &= ~(1<<(k-0xE0));
    } else if (!setKey(k, false)) {
        //not a modifier and not a key
        return 0;
    }
    sendNkroReport();
    return 1;
}

// Converts an Arduino keycode (Keys.h) to a HID usage, updating the modifiers.
// Returns the usage (0 if it was only a modifier) or -1 if the keycode is not valid
static int keycodeToUsage(uint8_t k, uint8_t &modifiers, bool pressed)
{
	if (k >= 136) {			// it's a non-printing key (not a modifier)
		return k - 136;
	} else if (k >= 128) {	// it's a modifier key
		if (pressed) {
			modifiers |= (1<<(k-128));
		} else {
			modifiers &= ~(1<<(k-128));
		}
		return 0;
	}
	// it's a printing key
	uint8_t usage = pgm_read_byte(_asciimap + k);
	if (!usage) {
		return -1;
	}
	if ((usage & ALT_GR) == ALT_GR) {
		if (pressed) modifiers |= 0x40; else modifiers &= ~(0x40);   // AltGr = right Alt
		usage &= 0x3F;
	} else if ((usage & SHIFT) == SHIFT) {
		if (pressed) modifiers |= 0x02; else modifiers &= ~(0x02);	// the left shift modifier
		usage &= 0x7F;
	}
	if (usage == ISO_REPLACEMENT) {
		usage = ISO_KEY;
	}
	return usage;
}

// press() adds the specified key (printing, non-printing, or modifier)
// to the persistent key report and sends the report.  Because of the way
// USB HID works, the host acts like the key remains pressed until we
// call release(), releaseAll(), or otherwise clear the report and resend.
size_t USBHIDKeyboard::press(uint8_t k)
{
	int usage = keycodeToUsage(k, _keyReport.modifiers, true);
	if (usage < 0 || (usage > 0 && !setKey(usage, true))) {
		setWriteError();
		return 0;
	}
	sendNkroReport();
	return 1;
}

// release() takes the specified key out of the persistent key report and
// sends the report.  This tells the OS the key is no longer pressed and that
// it shouldn't be repeated any more.
size_t USBHIDKeyboard::release(uint8_t k)
{
	int usage = keycodeToUsage(k, _keyReport.modifiers, false);
	if (usage < 0) {
		return 0;
	}
	if (usage > 0) {
		setKey(usage, false);
	}
	sendNkroReport();
	return 1;
}

void USBHIDKeyboard::releaseAll(void)
{
    memset(&_keyReport, 0, sizeof(_keyReport));
    sendNkroReport();
}

size_t USBHIDKeyboard::write(uint8_t c)
{
    uint8_t p = press(c);  // Keydown
    release(c);            // Keyup
    return p;              // just return the result of press() since release() almost always returns 1
}

size_t USBHIDKeyboard::write(const uint8_t *buffer, size_t size) {
    size_t n = 0;
    while (size--) {
        if (*buffer != '\r') {
            if (write(*buffer)) {
              n++;
            } else {
              break;
            }
        }
        buffer++;
    }
    return n;
}

#endif /* CONFIG_TINYUSB_HID_ENABLED */
