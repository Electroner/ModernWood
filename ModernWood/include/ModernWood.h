#pragma once

#include <Arduino.h>
#include <math.h>
#include <algorithm>
#include <USB.h>
#include <USBHIDKeyboard.h>
#include <USBHIDMediaKeys.h>
#include <USBHIDVendor.h>
#include <BleKeyboard.h>
#include <SPI.h>
#include <TFT_eSPI.h>
// For wifi disable
#include <WiFi.h>
#include "esp_bt.h"
#include "esp_bt_main.h"
#include <Adafruit_NeoPixel.h>
#include <NimBLEDevice.h>

#include <Keys.h>
#include <Layer.h>
#include <Macros.h>
#include <Images.h>

#include <Extra.h>
#include <customRGB.h>

#include <Preferences.h>
#include <esp_sleep.h>

//Modules
#include "ModulesMap.h"

// ################################################## CONFIGURATION PREFERENCES ##################################################

extern Preferences configurationModernWood;
extern bool ChangedConfig;

void loadUserConfiguration(int Menu, int Option, bool OpenConfig = true);
void loadUserConfiguration();

void saveUserConfiguration(int Menu, int Option, bool OpenConfig = true);
void saveUserConfiguration();

// Clamp loaded values to valid ranges (protects against old/corrupted NVS values)
void sanitizeUserConfiguration();

// ################################################## LED INDICATOR ##################################################

#define LED_INDICATOR_ENABLED
#define PIN_LED_INDICATOR 48 //Pin used to control the 
#define NUMBER_OF_LEDS 10
extern Adafruit_NeoPixel RgbLED;

extern int LedsBrightness;
extern int LedsActive;
extern RGB LedsColor;
extern int LedsMode;
extern int LedsSpeed;
const float HueStep = 0.01;
const float Saturation = 1.0;
const float ValueBrightness = 1.0;

extern int interval;
extern unsigned long lastUpdateTimeRainbow;

// Leds modes (LedsMode)
enum LedsModes {LedsModeStatic, LedsModeWhite, LedsModeRainbow, LedsModeReactive, LedsModeBreathing, LedsModeBattery, LedsModeCount};

// Set to true when the static/white leds must be repainted (avoids calling RgbLED.show() every loop)
extern bool ledsDirty;

// Paint the leds with the configured static color (or clear them if they are disabled)
void showStaticLedsColor();

// The 10 WS2812B are powered from the 3.3V regulator (ME6211, 500 mA) like the ESP32. At full white
// they would take ~600 mA, so the total leds current is limited (less while Bluetooth is on).
#define LED_CHANNEL_MAX_MA 20          // Current of one color channel at 255
#define LED_CURRENT_BUDGET_MA 250      // Maximum leds current
#define LED_CURRENT_BUDGET_BLE_MA 120  // Maximum leds current with Bluetooth on (radio current peaks)

// RgbLED.show() applying the current limit (use it always instead of RgbLED.show())
void ledsShow();

// Runs the current leds mode (call it from the main loop)
void updateLeds();

// Notifies the leds that a key has been pressed (reactive mode)
void ledsOnKeyPress();

// ################################################## POWER ##################################################

// 80 MHz is the minimum that Bluetooth allows and it is plenty for the keyboard (saves ~30-40 mA)
#define CPU_FREQUENCY_MHZ 80

// Shows on the display why the keyboard restarted if it was not a normal start (power loss, crash...)
void showResetReason();

// ################################################## BATTERY ##################################################

#define BATTERY_CHECK //Define if we want to check the battery level
#define PIN_BATTERY 1 //Pin used to read the battery level
#define BATTERY_DIVIDER_VOLTAGE 3.7
#define BATTERY_DIVIDER_VOLTAGE_DISCHARGED 3.3

#define BATTERY_DIVIDER_RESISTOR1 270000
#define BATTERY_DIVIDER_RESISTOR2 1000000
#define BATTERY_CHECK_INTERVAL 60000 // ms

#define BATTERY_ADC_EMPTY 2296 // Raw ADC reading at 0%
#define BATTERY_ADC_FULL 2606  // Raw ADC reading at 100%
#define BATTERY_ADC_SAMPLES 8  // Readings averaged per measurement

extern int BatteryEnabled;
extern uint8_t volatile batteryLevel;
extern uint8_t volatile batteryLevelLast;
extern bool batteryLevelChanged;
extern bool volatile batteryCheckPending;
extern portMUX_TYPE timerMux;

// Timer ISR: only flags that a measurement is due (analogRead is not ISR safe)
void IRAM_ATTR checkBatteryLevel();
// Reads the ADC and updates batteryLevel (call from the main loop)
void readBatteryLevel();

//Energy Save Mode
#define ENERGY_SAVE_MODE_TIME 300 // 5 minutes

extern int EnergySaveMode;
extern bool volatile goingToSleep;
extern bool volatile Sleeping;
extern bool timerSetupDone;
extern hw_timer_t *EnergyModetimer;
extern unsigned long volatile lastKeyPressTime;

void IRAM_ATTR onKeyPress();
void setupTimerEnergySave();
void checkEnergySaveMode();
void enterEnergySaveMode();
void wakeupHandler();

// ################################################## USB HID ##################################################

// The USB connection is detected from the USB stack itself (the PC has enumerated the keyboard),
// so a charger without data lines is not considered a USB connection.
#define PIN_USB_CONNECTED 2 //Pin of the tp4056 charging indicator (not used to detect the USB host)

extern int BLEEnabled;
extern int BleDevice; // Bluetooth device slot (0..2), shown as 1..3
extern int isBLEPreferred;
extern int isUSBPreferred;
extern bool connectionChanged; // For changing the display when the connection changes
extern bool isBluetoothOn;

extern bool volatile isUSBConnected;
extern bool volatile isBLEConnected;

// Where the key presses are sent
enum OutputTarget {OutputNone, OutputUSB, OutputBLE};
extern OutputTarget activeOutput;

// Register the HID devices used to send keys (call once, before using the keyboard)
void initKeyboardOutputs(BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, USBHIDMediaKeys &MediaKeys);

// Update isUSBConnected / isBLEConnected / activeOutput. Sets connectionChanged when something changes.
// Rules: if only one link is available it is used. If both are, "Preference Ble" (and not "Preference USB")
// selects BLE, otherwise USB is used.
void updateConnectionState();

// Release every key (normal and media) on every output and reset the matrix state
void releaseAllOutputs();

// Caps Lock / Num Lock state sent by the PC that is receiving the keys (bit0 Num, bit1 Caps)
uint8_t getHostLeds();

// ################################################## STATUS BAR ##################################################
// Caps Lock / Num Lock indicators, macro recording and charging (see StatusBar.cpp)
void statusBarInit();
void statusBarInvalidate();
void statusBarUpdate();
void statusBarDrawBattery();

// USB recovery. When the keyboard stays powered while the PC is off (5V standby on the USB port),
// it never sees a disconnection and sometimes the PC does not enumerate it again when it boots.
// The keyboard does a "virtual unplug" (USB soft disconnect + connect) when the PC turns off,
// when the PC boots and does not enumerate it, and when a key can not be sent.
#define USB_RECOVERY_ENABLED 1
#define USB_RECOVERY_PC_OFF_MS 5000     // Suspended (without remote wakeup) this long -> the PC is off
#define USB_RECOVERY_UNMOUNTED_MS 3000  // Was enumerated and has not been enumerated again for this long
#define USB_RECOVERY_RETRY_MS 10000     // Time between reconnections while still not enumerated
#define USB_RECOVERY_KEY_MS 1000        // A key was pressed but USB could not send for this long
#define USB_RECOVERY_WAKE_KEY_MS 5000   // The same, while the PC is waking up from sleep
#define USB_RECOVERY_DETACH_MS 300      // Time the keyboard stays "unplugged" so the PC notices it
#define USB_RECOVERY_MAX_KEY_ATTEMPTS 3 // Failed reconnections (triggered by keys) before restarting the ESP32

// Call it before USB.begin()
void usbRecoveryInit();
// Call it from the main loop
void usbHealthCheck();

// PC off / asleep. The USB tells it: the PC stops talking to the keyboard (USB suspended) or does
// not enumerate it. Then the screen and the leds are turned off (energy save mode) and they come
// back when the PC is on again. A key press shows the screen while the PC is off (to use the menu).
// With Bluetooth on nothing is turned off: the keyboard may be in use with another device.
#define HOST_OFF_SLEEP_ENABLED 1
#define HOST_OFF_DEBOUNCE_MS 3000 // The PC has to be off this long (it reconnects several times while booting)
#define HOST_OFF_IDLE_MS 15000    // Without key presses this long while the PC is off -> screen off

// Call it from the main loop
void hostPowerCheck();

// ################################################## DISPLAY ##################################################

//#define TFT_SCL 42  	// Pin SPI Clock (SCLK)
//#define TFT_SDA 41  	// Pin SPI out data (MOSI)
//#define TFT_RES 40    // Pin restart (RST)
//#define TFT_DC 39     // Pin data selection (DC)
//#define TFT_CS 38    	// Pin SPI selection chip (CS)
#define BLK_SCREEN 47   // GND -> OFF

//0,0							160,0
//X---------------------------X
//|							|
//|							|
//|							|
//|							|
//X---------------------------X
//0,80						160,80


#define DISPLAY_ENABLED
#define LOGO_TIME_MS 100 // Time the ModernWood logo is shown at startup
#define DISPLAY_WIDTH 80
#define DISPLAY_HEIGHT 160
#define DISPLAY_ROTATION 0
extern TFT_eSPI tft;
extern int DisplayEnabled;
extern int LanguageMenu;
extern int DisplayBrightness;
extern bool displayChanged;

// ################################################## KEYBOARD ##################################################

#define KEYBOARD_DISPLAY_SWITCH 10
#define DEBOUNCE_DELAY_FN 200

extern bool volatile WorkingAsKeyboard;
extern bool volatile interrupted_FN;
//millis var to debounce
extern unsigned int volatile last_interrupt_FN_time;

extern int KeyboardEnabled;

void IRAM_ATTR FNKeyboardDisplay();

// ################################################## OTHER ##################################################

extern bool inExternalFunctionMode; //To know if we are in the external function mode
extern bool executingCustomFunction; //To know if we are executing a custom function
//If there is a actual function begin exectued, which is the row and col of the key
extern int actualFunctionRow; 
extern int actualFunctionCol;

extern bool configurationReseted;

#define COD0 4  //Output pin X0 (GPIO4)
#define COD1 5  //Output pin X1 (GPIO5)
#define COD2 6  //Output pin X2 (GPIO6)
#define COD3 7  //Output pin X3 (GPIO7)

#define E0 15   //Input pin E0 
#define E1 16   //Input pin E1 
#define E2 17   //Input pin E2 
#define E3 18   //Input pin E3
#define E4 8    //Input pin E4
#define E5 9    //Input pin E5

// Array de lectura de Fila
const unsigned int ESwitch[KEYBOARDHEIGHT] = {E0, E1, E2, E3, E4, E5}; 

extern int TiempoDebounce;
extern bool SwitchState[KEYBOARDHEIGHT][KEYBOARDWIDTH];
extern bool SwitchLastState[KEYBOARDHEIGHT][KEYBOARDWIDTH];
extern unsigned long Debounce[KEYBOARDHEIGHT][KEYBOARDWIDTH];

//Config And menu
enum KeysDistribution {ArrEnter, ArrUp, ArrLeft, ArrDown, ArrRight, ArrEsc};
// Firmware version (shown with Enter on Info/Help -> Info, and sent to the web configurator)
#define FIRMWARE_VERSION "1.1"

enum Menus {MenuConfig, MenuBrightness, MenuLeds, MenuEnergy, MenuConnection, MenuInfoHelp};

//Size of the Submenus (number of options, the last one is the size of the submenu, and has to be the last one)
enum SubMenuConfig {_EnableDisplayOption, _EnableKeyboardOption, _DebounceOption, _LanguageMenuOption, SizeSubMenuConfig};
const String SubMenuConfigText[SizeSubMenuConfig] = {"Enable Display", "Enable Keyboard", "Debounce (ms)", "Language"};
const String SubMenuConfigTextES[SizeSubMenuConfig] = {"Activar Pantalla", "Activar Teclado", "Rebote (ms)", "Idioma"};
const String SubMenuConfigKeys[SizeSubMenuConfig] = {"ENADIS", "ENAKEY", "DEBNCE", "LANGUA"};
const String SubMenuConfigVarType[SizeSubMenuConfig] = {"bool", "bool", "int", "language"};
extern int* SubMenuConfigVar[SizeSubMenuConfig];

enum SubMenuBrightness {_BrightnessLeds, _BrightnessDisplay, SizeSubMenuBrightness}; 
const String SubMenuBrightnessText[SizeSubMenuBrightness] = {"Brightness Leds", "Brightness Display"};
const String SubMenuBrightnessTextES[SizeSubMenuBrightness] = {"Brillo Leds", "Brillo Pantalla"};
const String SubMenuBrightnessKeys[SizeSubMenuBrightness] = {"BRILED", "BRIDIS"};
const String SubMenuBrightnessVarType[SizeSubMenuBrightness] = {"int", "int"};
extern int* SubMenuBrightnessVar[SizeSubMenuBrightness];

enum SubMenuLeds {_EnableLeds, _LedsColor, _LedsMode, _LedsSpeed, SizeSubMenuLeds};
const String SubMenuLedsText[SizeSubMenuLeds] = {"Enable Leds", "Leds Color", "Leds Mode", "Leds Speed"};
const String SubMenuLedsTextES[SizeSubMenuLeds] = {"Activar Leds", "Color Leds", "Modo Leds", "Velocidad Leds"};
const String SubMenuLedsKeys[SizeSubMenuLeds] = {"ENALED", "LEDCOL", "LEDMOD", "LEDSPE"};
const String SubMenuLedsVarType[SizeSubMenuLeds] = {"bool", "rgb", "ledmode", "int"};
extern int* SubMenuLedsVar[SizeSubMenuLeds];

enum SubMenuEnergy {_EnableBattery, _DisplayMode, SizeSubMenuEnergy};
const String SubMenuEnergyText[SizeSubMenuEnergy] = {"Enable Battery", "Energy Save"};
const String SubMenuEnergyTextES[SizeSubMenuEnergy] = {"Activar Bateria", "Ahorro Energia"};
const String SubMenuEnergyKeys[SizeSubMenuEnergy] = {"ENABAT", "ENGSAV"};
const String SubMenuEnergyVarType[SizeSubMenuEnergy] = {"bool", "bool"};
extern int* SubMenuEnergyVar[SizeSubMenuEnergy];

// "Enable Ble" is NEVER stored: the keyboard always starts with Bluetooth off and it has to be enabled each time
enum SubMenuConnection {_EnableBle, _PreferenceBle, _PreferenceUSB, _BleDevice, SizeSubMenuConnection};
const String SubMenuConnectionText[SizeSubMenuConnection] = {"Enable Ble", "Preference Ble", "Preference USB", "Ble Device"};
const String SubMenuConnectionTextES[SizeSubMenuConnection] = {"Activar Ble", "Preferir Ble", "Preferir USB", "Dispositivo Ble"};
const String SubMenuConnectionKeys[SizeSubMenuConnection] = {"ENABLE", "PREBLE", "PREUSB", "BLEDEV"};
const String SubMenuConnectionVarType[SizeSubMenuConnection] = {"bool", "bool", "bool", "bleslot"};
extern int* SubMenuConnectionVar[SizeSubMenuConnection];

enum SubMenuInfoHelp {_DefaultConfig, _EspecialMode, _Info, _Help, _UpdateMode, SizeSubMenuInfoHelp};
const String SubMenuInfoHelpText[SizeSubMenuInfoHelp] = {"Default Config", "Especial Modes", "Info", "Help", "Update Mode"};
const String SubMenuInfoHelpTextES[SizeSubMenuInfoHelp] = {"Config. Defecto", "Modos Especiales", "Info", "Ayuda", "Modo Actualizar"};
const String SubMenuInfoHelpKeys[SizeSubMenuInfoHelp] = {"DEFCON", "ESPMODE", "KSINFO", "KSHELP", "UPDATE"};
const String SubMenuInfoHelpVarType[SizeSubMenuInfoHelp] = {"none", "none", "none", "none", "none"};

// Description of every submenu, indexed by the Menus enum (nullptr vars = nothing to store)
struct SubMenuDef
{
    int size;
    const String *text;   // English
    const String *textES; // Spanish
    const String *keys;
    const String *types;
    int **vars;
};
#define MENU_COUNT 6
extern const SubMenuDef SUBMENUS[MENU_COUNT];

// Variable of a menu option (nullptr if it has none) and change of a setting from the web
// configurator (applied, shown and stored like from the menu). Returns a CFG_* status
int *getMenuOptionVar(int menu, int option);
uint8_t setSettingFromConfigurator(int menu, int option, int value);

// Menu language (LanguageMenu): 0 English, 1 Spanish
enum Languages {LanguageEnglish, LanguageSpanish};
static inline bool isSpanish() { return LanguageMenu == LanguageSpanish; }
// Returns the text in the menu language
static inline const char *tr(const char *english, const char *spanish) { return isSpanish() ? spanish : english; }

//What are the positions of the keys that control the menu
#define KeyMenuEnterRow 2 //index
#define KeyMenuEnterCol 13 //index
#define KeyMenuUpRow 4 //index (-1 to position), lowest index of the 4 keys
#define KeyMenuUpCol 14 //index (-1 to position)
#define KeyMenuLeftRow 5 //index (-1 to position)
#define KeyMenuLeftCol 13 //index (-1 to position) Lowest index of the 4 keys
#define KeyMenuDownRow 5 //index (-1 to position)
#define KeyMenuDownCol 14 //index (-1 to position)
#define KeyMenuRightRow 5 //index (-1 to position)
#define KeyMenuRightCol 15 //index (-1 to position)
#define KeyMenuEscRow 0 //index (-1 to position)
#define KeyMenuEscCol 0 //index (-1 to position)

extern int option_selected;
extern int option_selected_submenu;

//Registers for the keys
extern bool MenuPressed[6]; //Enter, Up, Left, Down, Right
extern bool KeysPressedConfig[6]; //Enter, Up, Left, Down, Right
extern bool KeysPressedConfigLast[6]; //Enter, Up, Left, Down, Right
extern unsigned long KeysPressedConfigDebounce[6]; //Enter, Up, Left, Down, Right
extern bool InMenu;

const bool nums0_15[NUMSDEMUSIZE][NUMSDEMUWIDTH] = {{0, 0, 0, 0},
                                                {1, 0, 0, 0},
                                                {0, 1, 0, 0},
                                                {1, 1, 0, 0},
                                                {0, 0, 1, 0},
                                                {1, 0, 1, 0},
                                                {0, 1, 1, 0},
                                                {1, 1, 1, 0},
                                                {0, 0, 0, 1},
                                                {1, 0, 0, 1},
                                                {0, 1, 0, 1},
                                                {1, 1, 0, 1},
                                                {0, 0, 1, 1},
                                                {1, 0, 1, 1},
                                                {0, 1, 1, 1},
                                                {1, 1, 1, 1}};

void WorkingInExternalFunctionMode(TFT_eSPI &tft, BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, bool volatile &isBLEConnected, bool volatile &isUSBConnected);

void WorkingModeKeyboard(TFT_eSPI &tft, BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, bool volatile &isBLEConnected, bool volatile &isUSBConnected);

void WorkingModeDisplay(TFT_eSPI &tft, BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, bool volatile &isBLEConnected, bool volatile &isUSBConnected);

//Prints the Main menu options in the normal mode or inverted mode
int printMenuOptionNumber(TFT_eSPI &tft, int _option_selected, bool is_inverted);

//Prints the Sub menu options in the normal mode or inverted mode
int printSubMenuOptionNumber(TFT_eSPI &tft, int _option_selected,int _option_selected_submenu, bool is_inverted);

//Poisition of the configuration icon
void printMenuConfigDisplay(TFT_eSPI &tft);

//Poisition of the Brightness icon
void printMenuBrightnessDisplay(TFT_eSPI &tft);

//Poisition of the Leds icon
void printMenuLedsDisplay(TFT_eSPI &tft);
				
//Poisition of the Energy icon
void printMenuEnergyDisplay(TFT_eSPI &tft);

//Poisition of the Connection icon
void printMenuConnectionDisplay(TFT_eSPI &tft);

//Poisition of the InfoHelp icon
void printMenuInfoHelpDisplay(TFT_eSPI &tft);

//INVERTED ICONS
//Poisition of the configuration icon
void printMenuConfigDisplayInverted(TFT_eSPI &tft);

//Poisition of the Brightness icon
void printMenuBrightnessDisplayInverted(TFT_eSPI &tft);

//Poisition of the Leds icon
void printMenuLedsDisplayInverted(TFT_eSPI &tft);
				
//Poisition of the Energy icon
void printMenuEnergyDisplayInverted(TFT_eSPI &tft);

//Poisition of the Connection icon
void printMenuConnectionDisplayInverted(TFT_eSPI &tft);

//Poisition of the InfoHelp icon
void printMenuInfoHelpDisplayInverted(TFT_eSPI &tft);

//Print the menus and general part of the display black
void printGeneralDisplay(TFT_eSPI &tft);

// ################################################## UTILS ##################################################
//Transform the variables into Text
String varToText(String varType, int *var);

//Get the size of the submenu
int GetSizeSubMenu(int Menu);

//Change the config
void ChangeConfig(int Menu, int SubMenu, bool &changed_option_subMenu, bool right);

//Change the var depending on the type
void ChangeVar(String varType, int *var, bool &changed_option_subMenu, bool right);

//Apply the changes
void ApplyChanges(int Menu, int SubMenu);

// Leds Functions for rainbow effect
void rainbowEffect(Adafruit_NeoPixel& leds);

//Restart the chip in download (flashing) mode, so a new firmware can be uploaded without the BOOT button
void enterUpdateMode();

//Exit the special Function Mode (Macros, Media, etc)
void exitModule();