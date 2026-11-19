#include <ModernWood.h>
#include <Configurator.h>

//#define DEBUG

#ifdef DEBUG
#include "driver/temp_sensor.h"
#endif

// ################################################## MAIN ##################################################

void setup()
{
    // Lower consumption: the ESP32 runs at 80 MHz instead of 240 MHz
    setCpuFrequencyMhz(CPU_FREQUENCY_MHZ);

    // Load the all User Preferences configuration from the EEPROM
    configurationModernWood.begin("MWConfig", false);
    loadUserConfiguration();
    configurationModernWood.end();

    // Keymap, Right Ctrl layer and macros (editable from the web configurator)
    loadKeymaps();
    loadMacros();

#ifdef DEBUG
    // TEMPERATURE SENSOR ON CHIP
    temp_sensor_config_t temp_sensor = TSENS_CONFIG_DEFAULT();
    temp_sensor.dac_offset = TSENS_DAC_L2; // TSENS_DAC_L2 is default; L4(-40°C ~ 20°C), L2(-10°C ~ 80°C), L1(20°C ~ 100°C), L0(50°C ~ 125°C)
    temp_sensor_set_config(temp_sensor);
    temp_sensor_start();
#endif

    // Disable WiFi
    WiFi.mode(WIFI_OFF);

#ifdef DEBUG
    Serial.begin(115200);
    Serial.println("ModernWood Keyboard");
#endif

    // Battery
#ifdef BATTERY_CHECK
    // Create a timer object using hw_timer_t
    hw_timer_t *BatteryChecktimer = NULL;
    // Attach onTimer function to our timer.
    // 0 : timer number
    // 80 : 80 divider. 1 tick = 1 micro second. So this will make our timer run at 1Mhz
    // true : Count up
    BatteryChecktimer = timerBegin(0, 80, true);
    timerAttachInterrupt(BatteryChecktimer, &checkBatteryLevel, true);
    timerAlarmWrite(BatteryChecktimer, BATTERY_CHECK_INTERVAL * 1000, true); // 60 seconds interval
    // Enable our timer.
    timerAlarmEnable(BatteryChecktimer);

    // First reading now, instead of waiting for the first timer interrupt
    readBatteryLevel();
#endif

    // USB: the connection with the PC is detected from the USB stack (see updateConnectionState)

    // Keyboard
    pinMode(KEYBOARD_DISPLAY_SWITCH, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(KEYBOARD_DISPLAY_SWITCH), FNKeyboardDisplay, FALLING); // Function KEY Pushed (PullUp)

    pinMode(COD0, OUTPUT);
    pinMode(COD1, OUTPUT);
    pinMode(COD2, OUTPUT);
    pinMode(COD3, OUTPUT);

    pinMode(E0, INPUT_PULLUP);
    pinMode(E1, INPUT_PULLUP);
    pinMode(E2, INPUT_PULLUP);
    pinMode(E3, INPUT_PULLUP);
    pinMode(E4, INPUT_PULLUP);
    pinMode(E5, INPUT_PULLUP);

    // Led Configuration
    LedsColor.CalculateRGB(); // Color is in int format from the EEPROM
    LedsColor.rgbToHsv();     // So the color menu continues from the saved color
    if (LedsColor.v <= 0.0f || LedsColor.s <= 0.0f)
    {
        // Black/grey can not change its hue, start from a saturated color
        LedsColor.s = 1.0f;
        LedsColor.v = 1.0f;
    }
    RgbLED.begin();
    showStaticLedsColor();

    // Display
#ifdef DISPLAY_ENABLED
    // Dissable the display Image for noise with BLK_SCREEN pin
    pinMode(BLK_SCREEN, OUTPUT);

    analogWrite(BLK_SCREEN, LOW);
    tft.begin();
    tft.fillScreen(TFT_BLACK);

    tft.setRotation(3);
    tft.setFreeFont(&FreeSansBold9pt7b); // Altura de la fuente 12
    tft.setTextColor(TFT_WHITE);
    delay(50);
    analogWrite(BLK_SCREEN, HIGH);

    // Show in the screen the Image of the keyboard icon in the center 80x80 pixels in the Images.h
    tft.pushImage(40, 0, 80, 80, image_Icon, 0);
    delay(LOGO_TIME_MS);
    tft.fillScreen(TFT_BLACK);

    // Draw a line from 0,24 to 160,24
    tft.drawLine(0, SPLIT_LINE, DISPLAY_HEIGHT, SPLIT_LINE, TFT_WHITE);

    // Show the image_USB in the screen int the position 1,1 33x15 pixels
    tft.fillRect(USB_display_image.x,
                 USB_display_image.y,
                 USB_display_image.width,
                 USB_display_image.height,
                 TFT_BLACK);
    tft.pushImage(USB_display_image.x,
                  USB_display_image.y,
                  USB_display_image.width,
                  USB_display_image.height,
                  image_USB, 0);

    // Show the FNKeyboard
    tft.pushImage(KeyboardFN_display_image.x,
                  KeyboardFN_display_image.y,
                  KeyboardFN_display_image.width,
                  KeyboardFN_display_image.height,
                  image_KeyboardFN, 0);

    // Show the image_Battery in the screen int the position 1,127 34x19 pixels
    tft.pushImage(Battery_display_image.x,
                  Battery_display_image.y,
                  Battery_display_image.width,
                  Battery_display_image.height,
                  image_Battery, 0);

    tft.fillRect(Battery_Inside_display_image.x,
                 Battery_Inside_display_image.y,
                 Battery_Inside_display_image.width,
                 Battery_Inside_display_image.height, TFT_GREEN);

    // Caps Lock / Num Lock indicators (where the battery % was), macro REC and charging bolt
    statusBarInit();

    // If the last restart was not normal (power loss, crash), say it before showing the menu
    showResetReason();

    // MENU
    // configuration icons
    for (int i = 0; i < 6; i++)
    {
        printMenuOptionNumber(tft, i, false);
    }

    // Reset the font to the default
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setFreeFont(NULL);
    tft.setTextSize(1);

#endif

    // Set the keyboard Functions to noneFN and default
    inExternalFunctionMode = false;
    executingCustomFunction = false;
    actualFunctionRow = 0;
    actualFunctionCol = 0;

    // Energy Save mode
    attachInterrupt(digitalPinToInterrupt(E0), onKeyPress, FALLING);
    attachInterrupt(digitalPinToInterrupt(E1), onKeyPress, FALLING);
    attachInterrupt(digitalPinToInterrupt(E2), onKeyPress, FALLING);
    attachInterrupt(digitalPinToInterrupt(E3), onKeyPress, FALLING);
    attachInterrupt(digitalPinToInterrupt(E4), onKeyPress, FALLING);
    attachInterrupt(digitalPinToInterrupt(E5), onKeyPress, FALLING);

    // Set and activate timer only if EnergySaveMode is true
    if (EnergySaveMode)
    {
        setupTimerEnergySave();
        timerSetupDone = true;
#ifdef DEBUG
        Serial.println("Energy Save Mode Enabled");
#endif
    }
}

void loop()
{
    // Keyboards USB/BLE
    BleKeyboard bleKeyboard("ModernWood", "Electroner", 100);
    USBHIDKeyboard Keyboard;
    USBHIDMediaKeys MediaKeys; // Must be created before USB.begin() to be part of the HID descriptor
    USBHIDVendor ConfigChannel; // Channel used by the web configurator (also before USB.begin())
    initKeyboardOutputs(bleKeyboard, Keyboard, MediaKeys);

    // Start USB and BLE Keyboards
    bleKeyboard.setSlot(BleDevice);
    if (BLEEnabled)
    {
        bleKeyboard.begin();
        isBluetoothOn = true;
#ifdef DEBUG
        Serial.println("BLE Keyboard Started");
#endif
    }
    Keyboard.begin();
    MediaKeys.begin();
    ConfigChannel.begin();
    configuratorInit(ConfigChannel);
    // Detects when the PC turns off / boots to restart the USB connection
    usbRecoveryInit();
    // Remote wakeup: a key press wakes the PC from sleep (like a normal keyboard)
    USB.usbAttributes(TUSB_DESC_CONFIG_ATT_SELF_POWERED | TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP);
    USB.begin();

    //Release all keys
    Keyboard.releaseAll();
    if (bleKeyboard.isConnected())
    {
        bleKeyboard.releaseAll();
    }

#ifdef DEBUG
    unsigned int loop_counter = 0;
    unsigned int last_loop_time = millis();
    unsigned int secs = 0;
#endif

    while (true)
    {

#ifdef DEBUG
        // For debug purposes show how many times the loop is executed per second
        loop_counter++;
        if (millis() - last_loop_time > 1000)
        {
            Serial.print("Loop executed ");
            Serial.print(loop_counter);
            Serial.println(" times per second");

            Serial.print("Temperature: ");
            float result = 0;
            temp_sensor_read_celsius(&result);
            Serial.print(result);
            Serial.println(" °C");

            loop_counter = 0;
            last_loop_time = millis();

            secs++;
            Serial.print("Seconds: ");
            Serial.println(secs);

            //Show bluetooth status
            Serial.print("BLE Connected: ");
            Serial.println(bleKeyboard.isConnected());
        }

        // Read from serial
        char c = 'N';
        if (Serial.available())
        {
            c = Serial.read();
            Serial.print("Read from serial: ");
            Serial.println(c);
        }
        // Serial commands to test without the keyboard:
        //   f -> FN (keyboard/display mode)   e -> Esc   n -> Enter
        //   8/2/4/6 -> Up/Down/Left/Right     b/B -> battery -/+
        //   p -> send Play/Pause (media key)
        switch (c)
        {
        case 'f':
            WorkingAsKeyboard = !WorkingAsKeyboard;
            interrupted_FN = true;
            break;

        case 'e':
            MenuPressed[ArrEsc] = true;
            break;

        case 'n':
            MenuPressed[ArrEnter] = true;
            break;

        case '8':
            MenuPressed[ArrUp] = true;
            break;

        case '2':
            MenuPressed[ArrDown] = true;
            break;

        case '4':
            MenuPressed[ArrLeft] = true;
            break;

        case '6':
            MenuPressed[ArrRight] = true;
            break;

        case 'b':
            batteryLevel = batteryLevel > 0 ? batteryLevel - 1 : 0;
            batteryLevelChanged = true;
            break;

        case 'B':
            batteryLevel = batteryLevel < 100 ? batteryLevel + 1 : 100;
            batteryLevelChanged = true;
            break;

        case 'p':
            if (activeOutput == OutputUSB)
            {
                MediaKeys.write(MEDIA_USB_USAGE[MEDIA_PLAY_PAUSE]);
            }
            else if (activeOutput == OutputBLE)
            {
                bleKeyboard.write(MEDIA_BLE_REPORT[MEDIA_PLAY_PAUSE]);
            }
            break;

        default:
            break;
        }

#endif

        // ################################################## LOOP LOGIC ##################################################
        // Energy Save mode logic
        // If the Energy Save mode is enabled, enable the timer
        if (EnergySaveMode && !timerSetupDone)
        {
#ifdef DEBUG
            Serial.println("Energy Save Mode Enabled");
#endif
            setupTimerEnergySave();
            timerSetupDone = true;
        }
        else if (!EnergySaveMode && timerSetupDone)
        {
#ifdef DEBUG
            Serial.println("Energy Save Mode Disabled");
#endif
            // If the Energy Save mode is disabled, disable the timer
            if (EnergyModetimer != NULL)
            {
                timerAlarmDisable(EnergyModetimer);
                timerEnd(EnergyModetimer);
                EnergyModetimer = NULL;
                timerSetupDone = false;
#ifdef DEBUG
                Serial.println("Timer Disabled");
#endif
            }
        }
        // PC off or asleep -> screen and leds off; PC on -> back on
        hostPowerCheck();

        if (goingToSleep && !Sleeping)
        {
            // Call the function to go to sleep
            enterEnergySaveMode();
        }
        if (Sleeping && !goingToSleep)
        {
            // Call the function to wake up
            wakeupHandler();
        }

        // Battery logic to update the battery level
#ifdef BATTERY_CHECK
        if (batteryCheckPending)
        {
            readBatteryLevel();
        }
#endif
        if (batteryLevelChanged && BatteryEnabled && !Sleeping)
        {
            statusBarDrawBattery();
            batteryLevelChanged = false;

            // Update the bleKeyboard battery level
            bleKeyboard.setBatteryLevel(batteryLevel);
        }

        // Leds effects (static, white, rainbow, reactive, breathing, battery)
        updateLeds();

        // Detect USB/BLE connections and choose where the keys are sent
        usbHealthCheck();
        updateConnectionState();

        // Send the queued Bluetooth reports (they are spaced to not lose any, without blocking)
        bleKeyboard.task();

        // Requests from the web configurator (keymap, layer, macros, settings)
        configuratorPoll();

        // Caps Lock / Num Lock indicators, macro recording and charging
        statusBarUpdate();

        // Connection logic to update the connection icon (shows the link that is being used)
        bool showUSBIcon = (activeOutput == OutputUSB) || (activeOutput == OutputNone && !isBluetoothOn);
        if (showUSBIcon && connectionChanged && !Sleeping)
        {
            tft.fillRect(BLE_display_image.x,
                         BLE_display_image.y,
                         BLE_display_image.width,
                         BLE_display_image.height,
                         TFT_BLACK);
            tft.fillRect(Connection_display_image.x,
                         Connection_display_image.y,
                         Connection_display_image.width,
                         Connection_display_image.height,
                         TFT_BLACK);
            tft.pushImage(USB_display_image.x,
                          USB_display_image.y,
                          USB_display_image.width,
                          USB_display_image.height,
                          image_USB, 0);
            connectionChanged = false;
        }
        else if (connectionChanged && !Sleeping)
        {
            tft.fillRect(USB_display_image.x,
                         USB_display_image.y,
                         USB_display_image.width,
                         USB_display_image.height,
                         TFT_BLACK);
            tft.pushImage(BLE_display_image.x,
                          BLE_display_image.y,
                          BLE_display_image.width,
                          BLE_display_image.height,
                          image_BLE, 0);
            // If bluetooth has a connection show the bluetooth connection image
            if (isBLEConnected && !Sleeping)
            {
                tft.pushImage(Connection_display_image.x,
                              Connection_display_image.y,
                              Connection_display_image.width,
                              Connection_display_image.height,
                              image_Connection, 0);
            }
            else if(!Sleeping)
            {
                tft.fillRect(Connection_display_image.x,
                             Connection_display_image.y,
                             Connection_display_image.width,
                             Connection_display_image.height,
                             TFT_BLACK);
            }
            connectionChanged = false;
        }

        // TODO: Review WorkingAsKeyboard logic in the next lines
        // Display logic to update the display on/off and brightness
        if (*SubMenuConfigVar[_EnableDisplayOption] && displayChanged && !Sleeping)
        {
            // Set the brightness of the screen (ON)
            analogWrite(BLK_SCREEN, (int)(*SubMenuBrightnessVar[_BrightnessDisplay] * 2.55));
            displayChanged = false;
        }
        else if (displayChanged && !Sleeping && WorkingAsKeyboard)
        {
            // Display OFF
            analogWrite(BLK_SCREEN, LOW);
            displayChanged = false;
        }

        if(Sleeping && goingToSleep && displayChanged)
        {
            // Display OFF
            analogWrite(BLK_SCREEN, LOW);
            displayChanged = false;
        }

        // ################################################## KEYBOARD LOGIC ##################################################
        // Check if keyboard is executing a custom function
        if (inExternalFunctionMode)
        {
            if (executingCustomFunction)
            {
                (*MODULESFUNCARRAY[actualFunctionRow][actualFunctionCol])();
            }
            else
            {
                if (interrupted_FN)
                {
                    displayChanged = true;

                    // Erase all the screen and print the general display
                    printGeneralDisplay(tft);

                    // Reset the Macro and special function variables
                    actualFunctionRow = 0;
                    actualFunctionCol = 0;
                    inExternalFunctionMode = false;
                    executingCustomFunction = false;
                    interrupted_FN = false;
                }
                WorkingInExternalFunctionMode(tft, bleKeyboard, Keyboard, isBLEConnected, isUSBConnected);
            }
        }
        else
        {
            // Check if keyboard is working as Display Mode or Keyboard Mode
            // Also check if is USBPreferred or BLEPreferred
            if (WorkingAsKeyboard)
            {
                // From Display to Keyboard Mode
                if (interrupted_FN)
                {
                    displayChanged = true;

                    tft.fillRect(KeyboardFN_display_image.x,
                                 KeyboardFN_display_image.y,
                                 KeyboardFN_display_image.width,
                                 KeyboardFN_display_image.height,
                                 TFT_BLACK);
                    tft.pushImage(KeyboardFN_display_image.x,
                                  KeyboardFN_display_image.y,
                                  KeyboardFN_display_image.width,
                                  KeyboardFN_display_image.height,
                                  image_KeyboardFN, 0);
                    interrupted_FN = false;

                    // Erase all the screen and print the general display
                    printGeneralDisplay(tft);

                    // Repaint all the menu icons
                    for (int i = 0; i < 6; i++)
                    {
                        printMenuOptionNumber(tft, i, false);
                    }

                    // Here in the back to the Keyboard Mode we save the configuration if changed has been made
                    // Save the changes in the EEPROM opening the configuration descriptor
                    if (ChangedConfig)
                    {
                        if (!configurationReseted)
                        {
                            saveUserConfiguration();
#ifdef DEBUG
                            Serial.println("Configuration Saved");
#endif
                        }
                        else
                        {
                            // If no double press we dont reset the configuration
                            configurationReseted = false;
                        }

                        ChangedConfig = false;
                    }

                    // Function to set configuration of the keyboard (check BLEEnabled)
                    // Bluetooth is started/stopped/changed of device here, without restarting the keyboard
                    if (!BLEEnabled && isBluetoothOn)
                    {
#ifdef DEBUG
                        Serial.println("BLE Keyboard Stopped FN 1");
#endif
                        bleKeyboard.end();
                        isBluetoothOn = false;
                        connectionChanged = true;
                    }
                    else if (BLEEnabled && (!isBluetoothOn || bleKeyboard.getSlot() != BleDevice))
                    {
#ifdef DEBUG
                        Serial.println("BLE Keyboard Started FN 1");
#endif
                        bleKeyboard.end(); // Only does something when changing of device
                        bleKeyboard.setSlot(BleDevice);
                        // The radio start (calibration) has the biggest current peak: leds off meanwhile
                        RgbLED.clear();
                        RgbLED.show();
                        bleKeyboard.begin();
                        ledsDirty = true; // The leds come back with the next updateLeds()
                        bleKeyboard.setBatteryLevel(batteryLevel);
                        isBluetoothOn = true;
                        connectionChanged = true;
                    }
                }
                WorkingModeKeyboard(tft, bleKeyboard, Keyboard, isBLEConnected, isUSBConnected);
            }
            else
            {
                // From Keyboard to Display Mode
                if (interrupted_FN)
                {
                    analogWrite(BLK_SCREEN, 255);

                    tft.fillRect(DisplaydFN_display_image.x,
                                 DisplaydFN_display_image.y,
                                 DisplaydFN_display_image.width,
                                 DisplaydFN_display_image.height,
                                 TFT_BLACK);
                    tft.pushImage(DisplaydFN_display_image.x,
                                  DisplaydFN_display_image.y,
                                  DisplaydFN_display_image.width,
                                  DisplaydFN_display_image.height,
                                  image_DisplaydFN, 0);
                    interrupted_FN = false;
                    // Do not leave any key pressed in the PC while we are in the menu
                    releaseAllOutputs();

                    // Erase all the screen and print the general display
                    printGeneralDisplay(tft);

                    // Repaint all the menu icons
                    for (int i = 0; i < 6; i++)
                    {
                        printMenuOptionNumber(tft, i, false);
                    }
                    // Set option_selected to 0
                    option_selected = 0;
                    option_selected_submenu = 0;
                    InMenu = true;
                    // Print the option selected
                    printMenuOptionNumber(tft, option_selected, true);
                }
                WorkingModeDisplay(tft, bleKeyboard, Keyboard, isBLEConnected, isUSBConnected);
            }
        }
    }
}