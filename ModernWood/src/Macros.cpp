#include <Arduino.h>
#include <Preferences.h>
#include <Layer.h>
#include <Macros.h>

#define MACROS_NVS_NAMESPACE "MWMacros"

static MacroEvent macros[MACRO_SLOTS][MACRO_MAX_EVENTS];
static uint16_t macroCount[MACRO_SLOTS] = {0};

static MacroEvent recording[MACRO_MAX_EVENTS];
static uint16_t recordingCount = 0;
static bool recordingActive = false;

static void nvsKey(uint8_t slot, char *key)
{
    key[0] = 'M';
    key[1] = '1' + slot;
    key[2] = 0;
}

void loadMacros()
{
    Preferences prefs;
    if (!prefs.begin(MACROS_NVS_NAMESPACE, true))
    {
        return;
    }
    for (uint8_t slot = 0; slot < MACRO_SLOTS; slot++)
    {
        char key[3];
        nvsKey(slot, key);
        size_t len = prefs.getBytesLength(key);
        if (len > 0 && len <= sizeof(macros[slot]) && len % sizeof(MacroEvent) == 0)
        {
            prefs.getBytes(key, macros[slot], len);
            macroCount[slot] = len / sizeof(MacroEvent);
        }
    }
    prefs.end();
}

bool macroIsRecording()
{
    return recordingActive;
}

void macroStartRecording()
{
    recordingCount = 0;
    recordingActive = true;
}

void macroCancelRecording()
{
    recordingActive = false;
    recordingCount = 0;
}

void macroRecordEvent(uint8_t key, bool pressed)
{
    if (!recordingActive || recordingCount >= MACRO_MAX_EVENTS)
    {
        return;
    }
    recording[recordingCount].key = key;
    recording[recordingCount].pressed = pressed ? 1 : 0;
    recordingCount++;
}

bool macroSaveRecording(uint8_t slot, uint8_t ignoreTrailingKey)
{
    recordingActive = false;
    if (slot >= MACRO_SLOTS)
    {
        return false;
    }

    // Remove "layer key pressed, layer key released" at the end (it was used to save the macro)
    while (recordingCount >= 2 &&
           recording[recordingCount - 2].key == ignoreTrailingKey && recording[recordingCount - 2].pressed &&
           recording[recordingCount - 1].key == ignoreTrailingKey && !recording[recordingCount - 1].pressed)
    {
        recordingCount -= 2;
    }
    if (recordingCount >= 1 && recording[recordingCount - 1].key == ignoreTrailingKey && recording[recordingCount - 1].pressed)
    {
        recordingCount--;
    }

    // Release the keys that are still pressed at the end, so the macro never leaves keys stuck
    for (int i = 0; i < recordingCount && recordingCount < MACRO_MAX_EVENTS; i++)
    {
        if (!recording[i].pressed)
        {
            continue;
        }
        bool releasedLater = false;
        for (int j = i + 1; j < recordingCount; j++)
        {
            if (recording[j].key == recording[i].key)
            {
                releasedLater = !recording[j].pressed;
                break;
            }
        }
        if (!releasedLater)
        {
            recording[recordingCount].key = recording[i].key;
            recording[recordingCount].pressed = 0;
            recordingCount++;
        }
    }

    bool ok = macroSet(slot, recording, recordingCount);
    recordingCount = 0;
    return ok;
}

void macroPlay(uint8_t slot, void (*press)(uint8_t), void (*release)(uint8_t))
{
    if (slot >= MACRO_SLOTS)
    {
        return;
    }
    for (uint16_t i = 0; i < macroCount[slot]; i++)
    {
        if (macros[slot][i].pressed)
        {
            press(macros[slot][i].key);
        }
        else
        {
            release(macros[slot][i].key);
        }
        delay(MACRO_EVENT_DELAY_MS);
    }
}

uint16_t macroLength(uint8_t slot)
{
    return slot < MACRO_SLOTS ? macroCount[slot] : 0;
}

const MacroEvent *macroEvents(uint8_t slot)
{
    return slot < MACRO_SLOTS ? macros[slot] : nullptr;
}

bool macroSet(uint8_t slot, const MacroEvent *events, uint16_t count)
{
    if (slot >= MACRO_SLOTS || count > MACRO_MAX_EVENTS)
    {
        return false;
    }
    if (count > 0)
    {
        memcpy(macros[slot], events, count * sizeof(MacroEvent));
    }
    macroCount[slot] = count;

    Preferences prefs;
    if (!prefs.begin(MACROS_NVS_NAMESPACE, false))
    {
        return false;
    }
    char key[3];
    nvsKey(slot, key);
    if (count == 0)
    {
        prefs.remove(key);
    }
    else
    {
        prefs.putBytes(key, macros[slot], count * sizeof(MacroEvent));
    }
    prefs.end();
    return true;
}
