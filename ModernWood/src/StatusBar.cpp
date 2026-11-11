#include <ModernWood.h>
#include <Macros.h>

// ################################################## STATUS BAR ##################################################
// Top bar of the display, between the FN icon and the battery icon:
//
//   [USB/BLE] [FN] [Caps] [Num] (REC)  [Battery]
//
// The Caps Lock / Num Lock boxes show the state the PC sends to the keyboard (USB or BLE).
// While a macro is being recorded the borders of both boxes are red.
// A lightning bolt is drawn over the battery while it is charging.

// The two boxes fill the gap between the FN icon and the battery icon, with the battery height
#define LOCK_MARGIN 3 // Space to the FN icon, to the battery and between the boxes
#define LOCK_AREA_LEFT (KeyboardFN_display_image.x + KeyboardFN_display_image.width + LOCK_MARGIN)
#define LOCK_AREA_RIGHT (Battery_display_image.x - LOCK_MARGIN)
#define LOCK_BOX_W ((LOCK_AREA_RIGHT - LOCK_AREA_LEFT - LOCK_MARGIN) / 2)
#define LOCK_BOX_H (Battery_display_image.height)
#define LOCK_BOX_Y (Battery_display_image.y)
#define CAPS_BOX_X (LOCK_AREA_LEFT)
#define NUM_BOX_X (LOCK_AREA_RIGHT - LOCK_BOX_W)

#define CHARGING_ACTIVE_LEVEL LOW // TP4056 CHRG pin: pulled low while charging
#define CHARGING_CHECK_MS 500

#define HOST_LED_NUMLOCK 0x01
#define HOST_LED_CAPSLOCK 0x02

static int lastHostLeds = -1;
static int lastRecording = -1;
static int lastCharging = -1;
static unsigned long lastChargingCheck = 0;

static bool isCharging()
{
    return digitalRead(PIN_USB_CONNECTED) == CHARGING_ACTIVE_LEVEL;
}

static bool recordingShown = false;

static void drawLockBox(int x, bool on)
{
    uint16_t background = on ? TFT_WHITE : TFT_BLACK;
    uint16_t border = recordingShown ? TFT_RED : (on ? TFT_WHITE : TFT_DARKGREY);
    tft.fillRect(x, LOCK_BOX_Y, LOCK_BOX_W, LOCK_BOX_H, background);
    tft.drawRect(x, LOCK_BOX_Y, LOCK_BOX_W, LOCK_BOX_H, border);
    if (recordingShown)
    {
        tft.drawRect(x + 1, LOCK_BOX_Y + 1, LOCK_BOX_W - 2, LOCK_BOX_H - 2, border);
    }
}

// Caps Lock: up arrow, centered in its box
static void drawCapsLock(bool on)
{
    int x = CAPS_BOX_X;
    int y = LOCK_BOX_Y;
    int cx = x + LOCK_BOX_W / 2;
    uint16_t color = on ? TFT_BLACK : TFT_DARKGREY;
    drawLockBox(x, on);
    int top = y + 3;
    int baseY = y + LOCK_BOX_H / 2 + 1;
    int halfBase = 7;
    tft.fillTriangle(cx, top, cx - halfBase, baseY, cx + halfBase, baseY, color);
    tft.fillRect(cx - 3, baseY, 7, (y + LOCK_BOX_H - 4) - baseY, color);
}

// Num Lock: letter N, centered in its box
static void drawNumLock(bool on)
{
    int x = NUM_BOX_X;
    int y = LOCK_BOX_Y;
    uint16_t color = on ? TFT_BLACK : TFT_DARKGREY;
    drawLockBox(x, on);
    const int letterW = 12;
    const int stroke = 3;
    int left = x + (LOCK_BOX_W - letterW) / 2;
    int top = y + 4;
    int height = LOCK_BOX_H - 8;
    tft.fillRect(left, top, stroke, height, color);
    tft.fillRect(left + letterW - stroke, top, stroke, height, color);
    for (int t = 0; t < height; t++)
    {
        int dx = ((letterW - stroke) * t) / (height - 1);
        tft.fillRect(left + dx, top + t, stroke, 1, color);
    }
}

static void drawChargingBolt()
{
    int x0 = Battery_Inside_display_image.x;
    int y0 = Battery_Inside_display_image.y;
    int h = Battery_Inside_display_image.height;
    int cx = x0 + Battery_Inside_display_image.width / 2;
    int cy = y0 + h / 2;
    // Two triangles make the bolt, with a black outline so it is visible over any battery color
    tft.fillTriangle(cx + 3, y0, cx - 4, cy + 1, cx + 1, cy - 1, TFT_YELLOW);
    tft.fillTriangle(cx - 3, y0 + h - 1, cx + 4, cy - 1, cx - 1, cy + 1, TFT_YELLOW);
    tft.drawTriangle(cx + 3, y0, cx - 4, cy + 1, cx + 1, cy - 1, TFT_BLACK);
    tft.drawTriangle(cx - 3, y0 + h - 1, cx + 4, cy - 1, cx - 1, cy + 1, TFT_BLACK);
}

void statusBarDrawBattery()
{
    // Without battery measurement the battery is shown full (as before)
    int level = BatteryEnabled ? batteryLevel : 100;

    tft.fillRect(Battery_Inside_display_image.x,
                 Battery_Inside_display_image.y,
                 Battery_Inside_display_image.width,
                 Battery_Inside_display_image.height, TFT_BLACK);
    RGB levelColor;
    levelColor.r = 255 - (255 * level) / 100;
    levelColor.g = (255 * level) / 100;
    levelColor.b = 0;
    levelColor.CalculateColor();
    tft.fillRect(Battery_Inside_display_image.x,
                 Battery_Inside_display_image.y,
                 static_cast<int>(Battery_Inside_display_image.width * (level / 100.0f)),
                 Battery_Inside_display_image.height, levelColor.color);

    if (lastCharging == 1)
    {
        drawChargingBolt();
    }
}

void statusBarInit()
{
    pinMode(PIN_USB_CONNECTED, INPUT_PULLUP);
    statusBarInvalidate();
}

void statusBarInvalidate()
{
    lastHostLeds = -1;
    lastRecording = -1;
    lastCharging = -1;
    lastChargingCheck = 0;
}

void statusBarUpdate()
{
    if (Sleeping)
    {
        return;
    }

    int leds = getHostLeds();
    if (leds != lastHostLeds)
    {
        lastHostLeds = leds;
        drawCapsLock(leds & HOST_LED_CAPSLOCK);
        drawNumLock(leds & HOST_LED_NUMLOCK);
    }

    int recording = macroIsRecording() ? 1 : 0;
    if (recording != lastRecording)
    {
        lastRecording = recording;
        recordingShown = recording;
        // The recording is shown with red borders in both boxes
        drawCapsLock(leds & HOST_LED_CAPSLOCK);
        drawNumLock(leds & HOST_LED_NUMLOCK);
    }

    unsigned long now = millis();
    if (lastChargingCheck == 0 || now - lastChargingCheck >= CHARGING_CHECK_MS)
    {
        lastChargingCheck = now ? now : 1;
        int charging = isCharging() ? 1 : 0;
        if (charging != lastCharging)
        {
            lastCharging = charging;
            statusBarDrawBattery(); // Draws the bolt too when charging
        }
    }
}
