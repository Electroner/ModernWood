#pragma once

#include <USBHIDVendor.h>

// ################################################## WEB CONFIGURATOR ##################################################
//
// The keyboard exposes a vendor HID channel (usage page 0xFF00) next to the keyboard. The web
// configurator (Configurator/index.html, WebHID) uses it to read and change the keymap, the
// Right Ctrl layer, the macros and the settings. Everything is applied at once and stored in NVS.
//
// Every packet is 63 bytes (report ID HID_REPORT_ID_VENDOR):
//   Request : [0] 'M'  [1] command  [2..] arguments
//   Response: [0] 'M'  [1] command  [2] status (CFG_OK...)  [3..] data
//
//   CMD_HELLO        -> [3] protocol, [4] rows, [5] cols, [6] layer key, [7] macro slots,
//                       [8..9] macro max events, [10] leds modes, [11] menus, [12..] version (text)
//   CMD_GET_ROW      [2] map (0 keymap, 1 layer) [3] row   -> [3] map [4] row [5..20] 16 codes
//   CMD_SET_ROW      [2] map [3] row [4..19] 16 codes       (applied and stored)
//   CMD_RESET_MAPS                                          (keymap and layer back to defaults)
//   CMD_GET_MACRO    [2] slot [3..4] first event            -> [3] slot [4..5] total [6..7] first
//                                                              [8] n [9..] n events (key, pressed)
//   CMD_SET_MACRO    [2] slot [3..4] total [5..6] first [7] n [8..] n events
//                    (stored when the last chunk arrives; total 0 clears the macro)
//   CMD_GET_MENU     [2] menu                               -> [3] menu [4] options, then for each
//                                                              option: [type][int32 value]
//   CMD_SET_SETTING  [2] menu [3] option [4..7] int32       -> [3..6] value applied
//
// Integers are little endian.

#define CFG_PACKET_SIZE 63
#define CFG_MAGIC 'M'
#define CFG_PROTOCOL_VERSION 1
#define FIRMWARE_VERSION "2.0"

#define CMD_HELLO 0x01
#define CMD_GET_ROW 0x02
#define CMD_SET_ROW 0x03
#define CMD_RESET_MAPS 0x04
#define CMD_GET_MACRO 0x05
#define CMD_SET_MACRO 0x06
#define CMD_GET_MENU 0x07
#define CMD_SET_SETTING 0x08

#define CFG_OK 0
#define CFG_ERROR 1
#define CFG_READ_ONLY 2
#define CFG_UNKNOWN_COMMAND 3

// Setting types sent to the configurator
#define CFG_TYPE_NONE 0
#define CFG_TYPE_BOOL 1
#define CFG_TYPE_INT 2
#define CFG_TYPE_RGB 3
#define CFG_TYPE_LEDMODE 4
#define CFG_TYPE_LANGUAGE 5
#define CFG_TYPE_BLESLOT 6

// Must be called before USB.begin() with the vendor device already created
void configuratorInit(USBHIDVendor &vendor);

// Processes the pending requests (call it from the main loop)
void configuratorPoll();
