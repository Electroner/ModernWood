#pragma once

#include <stdint.h>

// ################################################## MACROS ##################################################
//
// A macro is a list of key events (press / release of a Keys.h keycode) that is replayed
// in order. They are recorded from the keyboard (Right Ctrl + Esc, type, Right Ctrl + slot key)
// or edited from the web configurator, and they are stored in the keyboard (NVS).

#define MACRO_MAX_EVENTS 128   // Events per macro (a key tap = 2 events)
#define MACRO_EVENT_DELAY_MS 8 // Time between replayed events

// One event: key code (Keys.h) and whether it is a press (1) or a release (0)
struct MacroEvent
{
    uint8_t key;
    uint8_t pressed;
};

void loadMacros();

bool macroIsRecording();
void macroStartRecording();
void macroCancelRecording();
// Called for every key sent to the PC while recording
void macroRecordEvent(uint8_t key, bool pressed);
// Stops the recording and stores it in <slot>. Trailing press+release events of <ignoreTrailingKey>
// (the layer key used to save) are removed and keys left pressed are released at the end.
bool macroSaveRecording(uint8_t slot, uint8_t ignoreTrailingKey);

// Replays a macro using the given press/release functions
void macroPlay(uint8_t slot, void (*press)(uint8_t), void (*release)(uint8_t));

// Access for the web configurator
uint16_t macroLength(uint8_t slot);
const MacroEvent *macroEvents(uint8_t slot);
bool macroSet(uint8_t slot, const MacroEvent *events, uint16_t count); // stores it in NVS
