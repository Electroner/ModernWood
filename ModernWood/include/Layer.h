#pragma once

#include <Keys.h>
#include <MediaKeys.h>

// ################################################## RIGHT CTRL LAYER ##################################################
//
// Hold LAYER_KEY and press a key with an action in the layer table to run that action
// (multimedia key, macro...).
//
//  - The layer key keeps working as a normal key: Right Ctrl + C is still Ctrl+C.
//  - Only the keys with an action are captured. When one of them is used, the layer key is
//    released towards the PC first, so the PC sees just the action and not "Ctrl + Play".
//  - Left Ctrl is NOT the layer key, so Left Ctrl + F4/F5... keep working as usual.
//
// The table below is the default one. It can be changed from the web configurator and it is
// stored in the keyboard (NVS).

#define LAYER_KEY KEY_RCONTROL

// Layer actions. Values 1..MEDIA_COUNT-1 are the MediaKey values (multimedia keys).
#define ACT_NONE MEDIA_NONE
#define ACT_MACRO_RECORD 0x40 // Start recording a macro (again: cancel the recording)
#define ACT_MACRO_1 0x41      // Play macro 1 (while recording: save the recording in slot 1)
#define ACT_MACRO_2 0x42
#define ACT_MACRO_3 0x43

#define MACRO_SLOTS 3

static inline bool isMediaAction(uint8_t action)
{
    return action != ACT_NONE && action < MEDIA_COUNT;
}

static inline bool isMacroSlotAction(uint8_t action)
{
    return action >= ACT_MACRO_1 && action < ACT_MACRO_1 + MACRO_SLOTS;
}

#define A_ ACT_NONE
// Same layout as KEYSKEYBOARD (Keys.h). Default actions (Right Ctrl + ...):
//   F1 Play/Pause  F2 Stop      F3 Previous   F4 Next
//   F5 Mute        F6 Volume -  F7 Volume +   F8 Calculator
//   F9 Mail        F10 Browser  F11 My PC     F12 Search
//   Esc: record a macro      Print Screen / Scroll Lock / Pause: macro 1 / 2 / 3
const uint8_t DEFAULT_LAYER[KEYBOARDHEIGHT][KEYBOARDWIDTH] = {
    {ACT_MACRO_RECORD, MEDIA_PLAY_PAUSE, MEDIA_STOP, MEDIA_PREV_TRACK, MEDIA_NEXT_TRACK, MEDIA_MUTE, MEDIA_VOLUME_DOWN, MEDIA_VOLUME_UP, MEDIA_CALCULATOR, MEDIA_MAIL, MEDIA_WWW_HOME, MEDIA_MY_COMPUTER, MEDIA_WWW_SEARCH, ACT_MACRO_1, ACT_MACRO_2, ACT_MACRO_3},
    {A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_},
    {A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_},
    {A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_},
    {A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_},
    {A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_, A_}};
#undef A_

// Keymap and layer in use (RAM copies, editable from the web configurator)
extern uint8_t KeyMap[KEYBOARDHEIGHT][KEYBOARDWIDTH];
extern uint8_t LayerMap[KEYBOARDHEIGHT][KEYBOARDWIDTH];

// Load the keymap/layer from NVS (or the defaults) / save them / go back to the defaults
void loadKeymaps();
void saveKeymaps();
void resetKeymaps();
