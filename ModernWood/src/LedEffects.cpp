#include <ModernWood.h>

// ################################################## LED EFFECTS ##################################################
// All the leds modes. RgbLED.show() blocks ~300us, so the animated modes are refreshed every
// LED_FRAME_MS and the static ones only when something changes (ledsDirty).

#define LED_FRAME_MS 20

static float reactiveLevel = 0.0f;
static unsigned long lastFrame = 0;
static int lastBatteryLevelShown = -1;

void ledsOnKeyPress()
{
    reactiveLevel = 1.0f;
}

void ledsShow()
{
    uint8_t *pixels = RgbLED.getPixels();
    uint16_t bytes = RgbLED.numPixels() * 3;
    uint32_t sum = 0;
    for (uint16_t i = 0; i < bytes; i++)
    {
        sum += pixels[i];
    }
    uint32_t budget = isBluetoothOn ? LED_CURRENT_BUDGET_BLE_MA : LED_CURRENT_BUDGET_MA;
    uint32_t current = sum * LED_CHANNEL_MAX_MA / 255;
    if (current > budget)
    {
        // Scale every channel down so the total stays inside the budget
        for (uint16_t i = 0; i < bytes; i++)
        {
            pixels[i] = (uint8_t)((pixels[i] * budget) / current);
        }
    }
    RgbLED.show();
}

static void fillLeds(float r, float g, float b)
{
    for (int i = 0; i < NUMBER_OF_LEDS; i++)
    {
        RgbLED.setPixelColor(i, (uint8_t)constrain(r, 0.0f, 255.0f),
                             (uint8_t)constrain(g, 0.0f, 255.0f),
                             (uint8_t)constrain(b, 0.0f, 255.0f));
    }
    ledsShow();
}

void updateLeds()
{
    if (*SubMenuLedsVar[_EnableLeds] == 0 || Sleeping)
    {
        return;
    }

    float brightness = *SubMenuBrightnessVar[_BrightnessLeds] / 100.0f;
    float speed = LedsSpeed / 100.0f; // 0..1
    unsigned long now = millis();
    bool newFrame = (now - lastFrame) >= LED_FRAME_MS;

    switch (LedsMode)
    {
    case LedsModeStatic:
        if (ledsDirty)
        {
            showStaticLedsColor();
            ledsDirty = false;
        }
        break;

    case LedsModeWhite:
        if (ledsDirty)
        {
            fillLeds(255 * brightness, 255 * brightness, 255 * brightness);
            ledsDirty = false;
        }
        break;

    case LedsModeRainbow:
        rainbowEffect(RgbLED);
        break;

    case LedsModeReactive:
        // Every key press lights the leds with the configured color, then they fade out.
        // Speed 0 -> 2 s fade, speed 100 -> 0.2 s fade
        if (newFrame && (reactiveLevel > 0.0f || ledsDirty))
        {
            lastFrame = now;
            ledsDirty = false;
            float level = reactiveLevel * reactiveLevel; // smoother fade
            fillLeds(LedsColor.r * brightness * level, LedsColor.g * brightness * level, LedsColor.b * brightness * level);
            float fadeMs = 2000.0f - speed * 1800.0f;
            reactiveLevel -= LED_FRAME_MS / fadeMs;
            if (reactiveLevel < 0.0f)
            {
                reactiveLevel = 0.0f;
            }
        }
        break;

    case LedsModeBreathing:
        // Speed 0 -> 6 s per breath, speed 100 -> 1 s
        if (newFrame)
        {
            lastFrame = now;
            float periodMs = 6000.0f - speed * 5000.0f;
            float phase = fmodf(now, periodMs) / periodMs;
            float level = 0.05f + 0.95f * (1.0f - cosf(2.0f * PI * phase)) / 2.0f;
            fillLeds(LedsColor.r * brightness * level, LedsColor.g * brightness * level, LedsColor.b * brightness * level);
        }
        break;

    case LedsModeBattery:
        // Red (empty) -> yellow -> green (full)
        if (ledsDirty || lastBatteryLevelShown != batteryLevel)
        {
            ledsDirty = false;
            lastBatteryLevelShown = batteryLevel;
            float level = batteryLevel / 100.0f;
            fillLeds(255 * (1.0f - level) * brightness, 255 * level * brightness, 0);
        }
        break;

    default:
        break;
    }
}
