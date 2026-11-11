#pragma once

#include <Keys.h>

// ################################################## MEDIA KEYS ##################################################
// Multimedia keys that can be sent over USB (Consumer Control) or BLE.
// They are used from the Right Ctrl layer, see Layer.h

enum MediaKey : uint8_t
{
    MEDIA_NONE = 0,
    MEDIA_PLAY_PAUSE,
    MEDIA_STOP,
    MEDIA_PREV_TRACK,
    MEDIA_NEXT_TRACK,
    MEDIA_MUTE,
    MEDIA_VOLUME_DOWN,
    MEDIA_VOLUME_UP,
    MEDIA_CALCULATOR,
    MEDIA_MAIL,
    MEDIA_WWW_HOME,
    MEDIA_MY_COMPUTER,
    MEDIA_WWW_SEARCH,
    MEDIA_WWW_BACK,
    MEDIA_WWW_STOP,
    MEDIA_WWW_BOOKMARKS,
    MEDIA_SELECT,
    MEDIA_COUNT
};

// USB HID Consumer page (0x0C) usages for each MediaKey
const uint16_t MEDIA_USB_USAGE[MEDIA_COUNT] = {
    0x0000, // MEDIA_NONE
    0x00CD, // MEDIA_PLAY_PAUSE
    0x00B7, // MEDIA_STOP
    0x00B6, // MEDIA_PREV_TRACK
    0x00B5, // MEDIA_NEXT_TRACK
    0x00E2, // MEDIA_MUTE
    0x00EA, // MEDIA_VOLUME_DOWN
    0x00E9, // MEDIA_VOLUME_UP
    0x0192, // MEDIA_CALCULATOR
    0x018A, // MEDIA_MAIL
    0x0223, // MEDIA_WWW_HOME
    0x0194, // MEDIA_MY_COMPUTER
    0x0221, // MEDIA_WWW_SEARCH
    0x0224, // MEDIA_WWW_BACK
    0x0226, // MEDIA_WWW_STOP
    0x022A, // MEDIA_WWW_BOOKMARKS
    0x0183, // MEDIA_SELECT
};

// BLE bitmask report for each MediaKey (must match the report map in BleKeyboard.cpp)
const uint8_t MEDIA_BLE_REPORT[MEDIA_COUNT][2] = {
    {0, 0},   // MEDIA_NONE
    {8, 0},   // MEDIA_PLAY_PAUSE
    {4, 0},   // MEDIA_STOP
    {2, 0},   // MEDIA_PREV_TRACK
    {1, 0},   // MEDIA_NEXT_TRACK
    {16, 0},  // MEDIA_MUTE
    {64, 0},  // MEDIA_VOLUME_DOWN
    {32, 0},  // MEDIA_VOLUME_UP
    {0, 2},   // MEDIA_CALCULATOR
    {0, 128}, // MEDIA_MAIL
    {128, 0}, // MEDIA_WWW_HOME
    {0, 1},   // MEDIA_MY_COMPUTER
    {0, 8},   // MEDIA_WWW_SEARCH
    {0, 32},  // MEDIA_WWW_BACK
    {0, 16},  // MEDIA_WWW_STOP
    {0, 4},   // MEDIA_WWW_BOOKMARKS
    {0, 64},  // MEDIA_SELECT
};

