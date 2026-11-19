#include <ModernWood.h>
#include "tusb.h"
#include "esp32-hal-tinyusb.h"
#include <Macros.h>
#include <Configurator.h>

int TiempoDebounce = 8; // Debounce time
bool SwitchState[KEYBOARDHEIGHT][KEYBOARDWIDTH] = {false};
bool SwitchLastState[KEYBOARDHEIGHT][KEYBOARDWIDTH] = {false};
unsigned long Debounce[KEYBOARDHEIGHT][KEYBOARDWIDTH] = {0};

int option_selected = 0;		 // MAIN MENU OPTION SELECTED (0-5)
int option_selected_submenu = 0; // SUBMENU OPTION SELECTED (0-n)

bool MenuPressed[6] = {false};					  // Enter, Up, Left, Down, Right
bool KeysPressedConfig[6] = {false};			  // Enter, Up, Left, Down, Right
bool KeysPressedConfigLast[6] = {false};		  // Enter, Up, Left, Down, Right
unsigned long KeysPressedConfigDebounce[6] = {0}; // Enter, Up, Left, Down, Right
bool InMenu = true;								  // Check if the user is in the Menu (True)
bool InSubConfig = false;						  // Check if the user is in the Sub Menu Config Option (True)

// ################################################## USER CONFIGURATION (PREFERENCES) ##################################################

int *SubMenuConfigVar[SizeSubMenuConfig] = {&DisplayEnabled, &KeyboardEnabled, &TiempoDebounce, &LanguageMenu};
int *SubMenuBrightnessVar[SizeSubMenuBrightness] = {&LedsBrightness, &DisplayBrightness};
int *SubMenuLedsVar[SizeSubMenuLeds] = {&LedsActive, &LedsColor.color, &LedsMode, &LedsSpeed};
int *SubMenuEnergyVar[SizeSubMenuEnergy] = {&BatteryEnabled, &EnergySaveMode};
int *SubMenuConnectionVar[SizeSubMenuConnection] = {&BLEEnabled, &isBLEPreferred, &isUSBPreferred, &BleDevice};

const SubMenuDef SUBMENUS[MENU_COUNT] = {
	{SizeSubMenuConfig, SubMenuConfigText, SubMenuConfigTextES, SubMenuConfigKeys, SubMenuConfigVarType, SubMenuConfigVar},
	{SizeSubMenuBrightness, SubMenuBrightnessText, SubMenuBrightnessTextES, SubMenuBrightnessKeys, SubMenuBrightnessVarType, SubMenuBrightnessVar},
	{SizeSubMenuLeds, SubMenuLedsText, SubMenuLedsTextES, SubMenuLedsKeys, SubMenuLedsVarType, SubMenuLedsVar},
	{SizeSubMenuEnergy, SubMenuEnergyText, SubMenuEnergyTextES, SubMenuEnergyKeys, SubMenuEnergyVarType, SubMenuEnergyVar},
	{SizeSubMenuConnection, SubMenuConnectionText, SubMenuConnectionTextES, SubMenuConnectionKeys, SubMenuConnectionVarType, SubMenuConnectionVar},
	{SizeSubMenuInfoHelp, SubMenuInfoHelpText, SubMenuInfoHelpTextES, SubMenuInfoHelpKeys, SubMenuInfoHelpVarType, nullptr},
};

Preferences configurationModernWood = Preferences();
bool ChangedConfig = false;

// Options that are never stored: Bluetooth must be enabled by hand after every start
static bool isVolatileOption(int Menu, int Option)
{
	return Menu == MenuConnection && Option == _EnableBle;
}

// Returns the variable linked to a menu option or nullptr if it has none
static int *getOptionVar(int Menu, int Option)
{
	if (Menu < 0 || Menu >= MENU_COUNT || Option < 0 || Option >= SUBMENUS[Menu].size || SUBMENUS[Menu].vars == nullptr)
	{
		return nullptr;
	}
	return SUBMENUS[Menu].vars[Option];
}

int *getMenuOptionVar(int menu, int option)
{
	return getOptionVar(menu, option);
}

uint8_t setSettingFromConfigurator(int menu, int option, int value)
{
	int *var = getOptionVar(menu, option);
	if (var == nullptr)
	{
		return CFG_ERROR;
	}
	// Bluetooth is only switched on/off from the keyboard menu
	if (isVolatileOption(menu, option))
	{
		return CFG_READ_ONLY;
	}

	*var = value;
	sanitizeUserConfiguration();

	if (SUBMENUS[menu].types[option] == "rgb")
	{
		LedsColor.CalculateRGB();
		LedsColor.rgbToHsv();
		if (LedsColor.v <= 0.0f || LedsColor.s <= 0.0f)
		{
			LedsColor.s = 1.0f;
			LedsColor.v = 1.0f;
		}
	}
	if (menu == MenuBrightness || menu == MenuConfig)
	{
		displayChanged = true;
	}
	if (menu == MenuConnection)
	{
		connectionChanged = true;
	}
	ApplyChanges(menu, option);
	saveUserConfiguration(menu, option);

	// If that submenu is on the screen, show the new value
	if (!WorkingAsKeyboard && !InMenu && option_selected == menu)
	{
		printSubMenuOptionNumber(tft, option_selected, option_selected_submenu, true);
	}
	return CFG_OK;
}

void loadUserConfiguration(int Menu, int Option, bool OpenConfig)
{
	int *var = getOptionVar(Menu, Option);
	// if the option is not valid we return (keeping default values)
	if (var == nullptr || isVolatileOption(Menu, Option))
	{
		return;
	}

	if (OpenConfig)
	{
		configurationModernWood.begin("MWConfig", false);
	}

	*var = configurationModernWood.getInt(SUBMENUS[Menu].keys[Option].c_str(), *var);

	if (OpenConfig)
	{
		configurationModernWood.end();
	}
}

void loadUserConfiguration()
{
	configurationModernWood.begin("MWConfig", false);

	// Load all the configuration
	for (int i = 0; i < MENU_COUNT; i++)
	{
		for (int j = 0; j < GetSizeSubMenu(i); j++)
		{
			loadUserConfiguration(i, j, false);
		}
	}

	// Remove the Bluetooth state stored by older firmwares, it must always start disabled
	if (configurationModernWood.isKey(SubMenuConnectionKeys[_EnableBle].c_str()))
	{
		configurationModernWood.remove(SubMenuConnectionKeys[_EnableBle].c_str());
	}

	configurationModernWood.end();

	BLEEnabled = 0;
	sanitizeUserConfiguration();
}

void saveUserConfiguration(int Menu, int Option, bool OpenConfig)
{
	int *var = getOptionVar(Menu, Option);
	if (var == nullptr || isVolatileOption(Menu, Option))
	{
		return;
	}

	if (OpenConfig)
	{
		configurationModernWood.begin("MWConfig", false);
	}

	configurationModernWood.putInt(SUBMENUS[Menu].keys[Option].c_str(), *var);

	if (OpenConfig)
	{
		configurationModernWood.end();
	}
}

void saveUserConfiguration()
{
	configurationModernWood.begin("MWConfig", false);

	// Save all the configuration
	for (int i = 0; i < MENU_COUNT; i++)
	{
		for (int j = 0; j < GetSizeSubMenu(i); j++)
		{
			saveUserConfiguration(i, j, false);
		}
	}

	configurationModernWood.end();
}

static int clampInt(int value, int minValue, int maxValue)
{
	return value < minValue ? minValue : (value > maxValue ? maxValue : value);
}

void sanitizeUserConfiguration()
{
	for (int i = 0; i < MENU_COUNT; i++)
	{
		for (int j = 0; j < GetSizeSubMenu(i); j++)
		{
			int *var = getOptionVar(i, j);
			if (var == nullptr)
			{
				continue;
			}
			const String &type = SUBMENUS[i].types[j];
			if (type == "bool")
			{
				*var = (*var != 0);
			}
			else if (type == "int")
			{
				*var = clampInt(*var, 0, 100);
			}
			else if (type == "ledmode")
			{
				*var = clampInt(*var, 0, LedsModeCount - 1);
			}
			else if (type == "language")
			{
				*var = clampInt(*var, 0, 1);
			}
			else if (type == "bleslot")
			{
				*var = clampInt(*var, 0, BLE_DEVICE_SLOTS - 1);
			}
		}
	}
}

// MAIN FUNCTIONS
//  ################################################## LED INDICATOR ##################################################

Adafruit_NeoPixel RgbLED = Adafruit_NeoPixel(NUMBER_OF_LEDS, PIN_LED_INDICATOR, NEO_GRB + NEO_KHZ800);
int LedsBrightness = 100;
int LedsActive = 1;
RGB LedsColor = RGB();
int LedsMode = 0;
int LedsSpeed = 50;

int interval = 250;
unsigned long lastUpdateTimeRainbow = 0;
bool ledsDirty = true;

void showStaticLedsColor()
{
	float brightness = (*SubMenuBrightnessVar[_BrightnessLeds] / 100.0f);
	for (int i = 0; i < NUMBER_OF_LEDS; i++)
	{
		RgbLED.setPixelColor(i, (int)(LedsColor.r * brightness),
							 (int)(LedsColor.g * brightness),
							 (int)(LedsColor.b * brightness));
	}
	if (*SubMenuLedsVar[_EnableLeds] == 0)
	{
		RgbLED.clear();
	}
	ledsShow();
}

// ################################################## BATTERY ##################################################

int BatteryEnabled = 0;
uint8_t volatile batteryLevel = 100;
uint8_t volatile batteryLevelLast = 100;
bool batteryLevelChanged = true;
bool volatile batteryCheckPending = false;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

// Energy Save Mode
int EnergySaveMode = 0;
bool volatile goingToSleep = false;
bool volatile Sleeping = false;
bool timerSetupDone = false;
hw_timer_t *EnergyModetimer = NULL;
unsigned long volatile lastKeyPressTime = 0;

void IRAM_ATTR checkBatteryLevel()
{
	// analogRead() is not safe inside an ISR, the reading is done in readBatteryLevel() from the loop
	batteryCheckPending = true;
}

void readBatteryLevel()
{
	batteryCheckPending = false;

	// Voltage divider: 4.2V (100%) to 3.7V (0%) -> raw ADC from BATTERY_ADC_EMPTY to BATTERY_ADC_FULL
	long raw = 0;
	for (int i = 0; i < BATTERY_ADC_SAMPLES; i++)
	{
		raw += analogRead(PIN_BATTERY);
	}
	raw /= BATTERY_ADC_SAMPLES;

	// Computed as a signed value: with an uint8_t a negative result wrapped around and showed 100%
	long level = map(raw, BATTERY_ADC_EMPTY, BATTERY_ADC_FULL, 0, 100);
	level = constrain(level, 0, 100);

	batteryLevel = (uint8_t)level;
	if (batteryLevel != batteryLevelLast)
	{
		batteryLevelLast = batteryLevel;
		batteryLevelChanged = true;
	}
}

void IRAM_ATTR onKeyPress()
{
	portENTER_CRITICAL_ISR(&timerMux);
	lastKeyPressTime = millis();

	if(Sleeping)
	{
		goingToSleep = false;
	}
	portEXIT_CRITICAL_ISR(&timerMux);
}

void setupTimerEnergySave()
{
	// Set and activate the timer to check the power saving mode every 1 second
	EnergyModetimer = timerBegin(1, 80, true); // 80 prescaler for 1 MHz clock
	timerAttachInterrupt(EnergyModetimer, &checkEnergySaveMode, true);
	timerAlarmWrite(EnergyModetimer, 10000000, true); // 10 sec
	timerAlarmEnable(EnergyModetimer);
}

void IRAM_ATTR checkEnergySaveMode()
{
	portENTER_CRITICAL_ISR(&timerMux);
	// If no key has been pressed in 5 minutes, activate power saving mode
	if (millis() - lastKeyPressTime >= ENERGY_SAVE_MODE_TIME * 1000)
	{
		goingToSleep = true;
	}
	portEXIT_CRITICAL_ISR(&timerMux);
}

void enterEnergySaveMode()
{
	// Turn off the RGB LEDs
	RgbLED.clear();
	RgbLED.show();

	// Turn off the screen
	analogWrite(BLK_SCREEN, LOW);
	displayChanged = true;

	// Turn on the power saving mode flag
	Sleeping = true;
}

void wakeupHandler()
{
	// To ensure that the device does not enter power saving mode again
	lastKeyPressTime = millis();

	// Turn on the screen (only if it is enabled, or the menu is open)
	if (DisplayEnabled || !WorkingAsKeyboard)
	{
		analogWrite(BLK_SCREEN, (int)(*SubMenuBrightnessVar[_BrightnessDisplay] * 2.55));
	}

	// Turn on the RGB LEDs
	showStaticLedsColor();
	ledsDirty = true;

	// Turn on flags for the modes
	connectionChanged = true;
	statusBarInvalidate();
	batteryLevelChanged = true;

	// Turn off the power saving mode flag
	goingToSleep = false;
	Sleeping = false;
}

// ################################################## USB HID ##################################################

int BLEEnabled = 0; // 1 if BLE is enabled 0 if not (never stored, always starts disabled)
int BleDevice = 0;  // Bluetooth device slot
int isBLEPreferred = 0;
int isUSBPreferred = 1;
bool connectionChanged = false;
bool isBluetoothOn = false; // To know if the bluetooth is on or off

bool volatile isUSBConnected = false;
bool volatile isBLEConnected = false;
OutputTarget activeOutput = OutputNone;

static BleKeyboard *bleOutput = nullptr;
static USBHIDKeyboard *usbOutput = nullptr;
static USBHIDMediaKeys *usbMediaOutput = nullptr;

uint8_t getHostLeds()
{
	if (activeOutput == OutputUSB && usbOutput != nullptr)
	{
		return usbOutput->getLeds();
	}
	if (activeOutput == OutputBLE && bleOutput != nullptr)
	{
		return bleOutput->getLeds();
	}
	return 0;
}

void initKeyboardOutputs(BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, USBHIDMediaKeys &MediaKeys)
{
	bleOutput = &bleKeyboard;
	usbOutput = &Keyboard;
	usbMediaOutput = &MediaKeys;
}

// ---------------------------------------------- USB recovery ----------------------------------------------
// The keyboard usually stays powered while the PC is off (5V standby on the USB port), so it never sees
// a real disconnection and sometimes the PC does not enumerate it again when it boots (it had to be
// unplugged). To avoid it the keyboard does a "virtual unplug" (USB soft disconnect + connect):
//  - When the PC turns off: the USB is suspended without remote wakeup (a sleeping PC allows the
//    keyboard to wake it up, a PC that is off does not) -> the next boot finds a "just plugged" keyboard.
//  - When the PC boots and does not enumerate the keyboard again (it worked before).
//  - When a key is pressed and the USB can not send it.

static bool usbWasEverMounted = false;		 // Only recover a link that has worked before (not a USB charger)
static unsigned long usbUnmountedSince = 0;	 // 0 = mounted
static unsigned long usbSuspendedSince = 0;	 // 0 = not suspended
static bool usbOffReconnectDone = false;	 // Only one virtual unplug each time the PC turns off
static unsigned long usbLastReconnect = 0;
static unsigned long usbDetachedAt = 0;		 // != 0 while the keyboard is "unplugged"
static unsigned long usbKeyFailedSince = 0;	 // 0 = no key pending to be sent
static uint8_t usbKeyRecoveryAttempts = 0;
static volatile bool usbWakeupArmed = false; // The PC is suspended and allows the keyboard to wake it up

static void usbEventHandler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
	if (id == ARDUINO_USB_SUSPEND_EVENT && data != nullptr)
	{
		usbWakeupArmed = ((arduino_usb_event_data_t *)data)->suspend.remote_wakeup_en;
	}
	else if (id == ARDUINO_USB_RESUME_EVENT || id == ARDUINO_USB_STARTED_EVENT || id == ARDUINO_USB_STOPPED_EVENT)
	{
		usbWakeupArmed = false;
	}
}

void usbRecoveryInit()
{
	USB.onEvent(usbEventHandler);
}

static unsigned long nonZeroMillis()
{
	unsigned long now = millis();
	return now ? now : 1;
}

// The same as unplugging the cable. It is plugged again from usbHealthCheck() (without blocking the keys)
static void usbSoftReconnect()
{
	releaseAllOutputs();
	tud_disconnect();
	usbDetachedAt = nonZeroMillis();
	usbLastReconnect = usbDetachedAt;
	usbKeyFailedSince = 0;
}

// A key had to be sent over USB but the PC is not listening (suspended or not ready)
static void usbKeyNotSent()
{
	// If the PC is sleeping and allows it, the key wakes it up (like a normal keyboard)
	if (tud_suspended())
	{
		tud_remote_wakeup();
	}
#if !USB_RECOVERY_ENABLED
	return;
#endif
	if (usbKeyFailedSince == 0)
	{
		usbKeyFailedSince = nonZeroMillis();
	}
}

void usbHealthCheck()
{
#if !USB_RECOVERY_ENABLED
	return;
#endif
	unsigned long now = millis();

	// Plug the keyboard again after a virtual unplug
	if (usbDetachedAt != 0)
	{
		if (now - usbDetachedAt >= USB_RECOVERY_DETACH_MS)
		{
			usbDetachedAt = 0;
			tud_connect();
		}
		return;
	}

	bool mounted = tud_mounted();
	bool suspended = tud_suspended();

	if (mounted)
	{
		usbWasEverMounted = true;
		usbUnmountedSince = 0;
	}
	else if (usbUnmountedSince == 0)
	{
		usbUnmountedSince = nonZeroMillis();
	}

	if (suspended)
	{
		if (usbSuspendedSince == 0)
		{
			usbSuspendedSince = nonZeroMillis();
		}
	}
	else
	{
		usbSuspendedSince = 0;
		usbOffReconnectDone = false;
	}

	if (tud_ready())
	{
		// Everything works: forget the failures
		usbKeyFailedSince = 0;
		usbKeyRecoveryAttempts = 0;
		return;
	}

	// 1) The PC turned off (suspended and it can not be woken up by the keyboard)
	if (mounted && suspended && !usbWakeupArmed && !usbOffReconnectDone &&
		now - usbSuspendedSince > USB_RECOVERY_PC_OFF_MS)
	{
		usbOffReconnectDone = true;
		usbSoftReconnect();
		return;
	}

	// 2) The PC booted and did not enumerate us again
	if (usbWasEverMounted && !mounted &&
		now - usbUnmountedSince > USB_RECOVERY_UNMOUNTED_MS &&
		now - usbLastReconnect > USB_RECOVERY_RETRY_MS)
	{
		usbSoftReconnect();
		return;
	}

	// 3) The user is typing but the USB can not send (a sleeping PC gets more time to wake up)
	unsigned long keyTimeout = usbWakeupArmed ? USB_RECOVERY_WAKE_KEY_MS : USB_RECOVERY_KEY_MS;
	if (usbKeyFailedSince != 0 && now - usbKeyFailedSince > keyTimeout)
	{
		usbKeyFailedSince = 0;
		if (usbKeyRecoveryAttempts >= USB_RECOVERY_MAX_KEY_ATTEMPTS && !isBluetoothOn)
		{
			// The USB stack did not recover: restart the keyboard (like unplugging the cable).
			// Not with Bluetooth on: it would be switched off (it always starts disabled)
			ESP.restart();
		}
		if (usbKeyRecoveryAttempts < 255)
		{
			usbKeyRecoveryAttempts++;
		}
		usbSoftReconnect();
	}
}

void updateConnectionState()
{
	bool usb = tud_mounted();
	bool ble = isBluetoothOn && bleOutput != nullptr && bleOutput->isConnected();

	OutputTarget target = OutputNone;
	if (usb && ble)
	{
		target = (isBLEPreferred && !isUSBPreferred) ? OutputBLE : OutputUSB;
	}
	else if (usb)
	{
		target = OutputUSB;
	}
	else if (ble)
	{
		target = OutputBLE;
	}

	if (usb != isUSBConnected || ble != isBLEConnected || target != activeOutput)
	{
		// Do not leave keys pressed on the output we are leaving
		if (target != activeOutput)
		{
			releaseAllOutputs();
		}
		isUSBConnected = usb;
		isBLEConnected = ble;
		activeOutput = target;
		connectionChanged = true;
	}
}

// ---------------------------------------------- PC off / asleep ----------------------------------------------

static bool hostOff = false;			  // Debounced state
static bool hostOffRaw = false;			  // Last reading
static unsigned long hostOffRawSince = 0; // When the last reading started

void hostPowerCheck()
{
#if !HOST_OFF_SLEEP_ENABLED
	return;
#endif
	unsigned long now = millis();
	bool off = !tud_mounted() || tud_suspended();

	if (off != hostOffRaw)
	{
		hostOffRaw = off;
		hostOffRawSince = now;
	}

	if (!off && hostOff)
	{
		// The PC is on again (or woke up): screen and leds back on at once
		hostOff = false;
		if (Sleeping || goingToSleep)
		{
			goingToSleep = false;
		}
		return;
	}

	if (off && !hostOff && now - hostOffRawSince >= HOST_OFF_DEBOUNCE_MS)
	{
		hostOff = true;
	}

	// While the PC is off the screen turns off when the keys are not used (a key shows it again)
	if (hostOff && !isBluetoothOn && !Sleeping && !goingToSleep &&
		now - lastKeyPressTime >= HOST_OFF_IDLE_MS)
	{
		goingToSleep = true;
	}
}

// ################################################## DISPLAY ##################################################

TFT_eSPI tft = TFT_eSPI(DISPLAY_WIDTH, DISPLAY_HEIGHT); // Invoke custom library
int DisplayEnabled = 1;
int LanguageMenu = 0;
int DisplayBrightness = 100;
bool displayChanged = true;

// ################################################## KEYBOARD ##################################################

bool volatile WorkingAsKeyboard = true;
bool volatile interrupted_FN = false;
// millis var to debounce
unsigned int volatile last_interrupt_FN_time = 0;

int KeyboardEnabled = 1;

// Swap bettwen the keyboard and the display mode when the FN key is pressed
void IRAM_ATTR FNKeyboardDisplay()
{
	unsigned int interrupt_time = millis();
	if (interrupt_time - last_interrupt_FN_time > DEBOUNCE_DELAY_FN)
	{
		// Changes the mode of the keyboard and set the interrupt Flag
		WorkingAsKeyboard = !WorkingAsKeyboard;
		interrupted_FN = true;
		lastKeyPressTime = interrupt_time;
		last_interrupt_FN_time = interrupt_time;
	}
}

// ################################################## OTHERS ##################################################

bool inExternalFunctionMode = false;  // To know if we are in the external function mode
bool executingCustomFunction = false; // To know if we are executing a custom function
// If there is a actual function begin exectued, which is the row and col of the key
int actualFunctionRow = 0;
int actualFunctionCol = 0;

bool configurationReseted = false; // To know if the configuration has been reseted

// ################################################## MODES ##################################################

// Select the column <col> in the 74HC154 demultiplexer
static inline void selectColumn(int col)
{
	digitalWrite(COD0, nums0_15[col][0]);
	digitalWrite(COD1, nums0_15[col][1]);
	digitalWrite(COD2, nums0_15[col][2]);
	digitalWrite(COD3, nums0_15[col][3]);
	delayMicroseconds(10); // Short delay for signal stabilization
}

void WorkingInExternalFunctionMode(TFT_eSPI &tft, BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, bool volatile &isBLEConnected, bool volatile &isUSBConnected)
{
	for (int i = 0; i < KEYBOARDWIDTH; i++)
	{
		selectColumn(i);
		for (int k = 0; k < KEYBOARDHEIGHT; k++)
		{
			// If any switch is pressed we set the actualFunctionRow and actualFunctionCol
			if (!digitalRead(ESwitch[k]))
			{
				actualFunctionRow = k;
				actualFunctionCol = i;

				// And set the executingCustomFunction to true
				executingCustomFunction = true;
				return;
			}
		}
	}
}

// ---------------------------------------------- Key output (USB / BLE) ----------------------------------------------

// ---------------------------------------------- Keymap / layer (editable) ----------------------------------------------

uint8_t KeyMap[KEYBOARDHEIGHT][KEYBOARDWIDTH];
uint8_t LayerMap[KEYBOARDHEIGHT][KEYBOARDWIDTH];

#define KEYMAPS_NVS_NAMESPACE "MWKeys"

void resetKeymaps()
{
	memcpy(KeyMap, KEYSKEYBOARD, sizeof(KeyMap));
	memcpy(LayerMap, DEFAULT_LAYER, sizeof(LayerMap));
}

void loadKeymaps()
{
	resetKeymaps();
	Preferences prefs;
	if (prefs.begin(KEYMAPS_NVS_NAMESPACE, true))
	{
		if (prefs.getBytesLength("KEYMAP") == sizeof(KeyMap))
		{
			prefs.getBytes("KEYMAP", KeyMap, sizeof(KeyMap));
		}
		if (prefs.getBytesLength("LAYER") == sizeof(LayerMap))
		{
			prefs.getBytes("LAYER", LayerMap, sizeof(LayerMap));
		}
		prefs.end();
	}
}

void saveKeymaps()
{
	Preferences prefs;
	if (prefs.begin(KEYMAPS_NVS_NAMESPACE, false))
	{
		prefs.putBytes("KEYMAP", KeyMap, sizeof(KeyMap));
		prefs.putBytes("LAYER", LayerMap, sizeof(LayerMap));
		prefs.end();
	}
}

// ---------------------------------------------- Key output (USB / BLE) ----------------------------------------------

// Layer action being run by each matrix position (ACT_NONE if it is sending a normal key)
static uint8_t ActiveAction[KEYBOARDHEIGHT][KEYBOARDWIDTH] = {{ACT_NONE}};
static bool layerHeld = false;	 // The layer key is physically pressed
static bool layerHidden = false; // The layer key has been released towards the PC because a layer action was used
static bool playingMacro = false;

static void outputPress(uint8_t key)
{
	if (macroIsRecording() && !playingMacro)
	{
		macroRecordEvent(key, true);
	}

	if (activeOutput == OutputUSB)
	{
		if (!tud_ready())
		{
			usbKeyNotSent();
		}
		usbOutput->press(key);
	}
	else if (activeOutput == OutputBLE)
	{
		bleOutput->press(key);
	}
}

static void outputRelease(uint8_t key)
{
	if (macroIsRecording() && !playingMacro)
	{
		macroRecordEvent(key, false);
	}

	if (activeOutput == OutputUSB)
	{
		usbOutput->release(key);
	}
	else if (activeOutput == OutputBLE)
	{
		bleOutput->release(key);
	}
}

static void outputMediaPress(uint8_t media)
{
	if (activeOutput == OutputUSB)
	{
		if (!tud_ready())
		{
			usbKeyNotSent();
		}
		usbMediaOutput->press(MEDIA_USB_USAGE[media]);
	}
	else if (activeOutput == OutputBLE)
	{
		bleOutput->press(MEDIA_BLE_REPORT[media]);
	}
}

static void outputMediaRelease(uint8_t media)
{
	if (activeOutput == OutputUSB)
	{
		// The USB consumer report only holds one usage, releasing clears it
		usbMediaOutput->release();
	}
	else if (activeOutput == OutputBLE)
	{
		bleOutput->release(MEDIA_BLE_REPORT[media]);
	}
}

// Runs a non media layer action (macros)
static void runLayerAction(uint8_t action)
{
	if (action == ACT_MACRO_RECORD)
	{
		if (macroIsRecording())
		{
			macroCancelRecording();
		}
		else
		{
			macroStartRecording();
		}
	}
	else if (isMacroSlotAction(action))
	{
		uint8_t slot = action - ACT_MACRO_1;
		if (macroIsRecording())
		{
			// Do not keep the layer key in the recording if it ended up pressed+released at the end
			macroSaveRecording(slot, LAYER_KEY);
		}
		else
		{
			playingMacro = true;
			macroPlay(slot, outputPress, outputRelease);
			playingMacro = false;
		}
	}
}

static void onKeyDown(int row, int col)
{
	uint8_t key = KeyMap[row][col];
	if (key == KEY_NONE)
	{
		return;
	}

	ledsOnKeyPress();

	if (key == LAYER_KEY)
	{
		layerHeld = true;
		layerHidden = false;
		outputPress(key);
		return;
	}

	uint8_t action = LayerMap[row][col];
	if (layerHeld && action != ACT_NONE)
	{
		// Hide the layer key from the PC so it receives "Play" and not "Ctrl + Play"
		if (!layerHidden)
		{
			outputRelease(LAYER_KEY);
			layerHidden = true;
		}
		ActiveAction[row][col] = action;
		if (isMediaAction(action))
		{
			outputMediaPress(action);
		}
		else
		{
			runLayerAction(action);
		}
		return;
	}

	// Normal key while the layer key is still held after an action: the PC must see the layer key again
	if (layerHeld && layerHidden)
	{
		outputPress(LAYER_KEY);
		layerHidden = false;
	}
	outputPress(key);
}

static void onKeyUp(int row, int col)
{
	uint8_t key = KeyMap[row][col];
	if (key == KEY_NONE)
	{
		return;
	}

	uint8_t action = ActiveAction[row][col];
	if (action != ACT_NONE)
	{
		if (isMediaAction(action))
		{
			outputMediaRelease(action);
		}
		ActiveAction[row][col] = ACT_NONE;
		return;
	}

	if (key == LAYER_KEY)
	{
		if (!layerHidden)
		{
			outputRelease(key);
		}
		layerHeld = false;
		layerHidden = false;
		return;
	}

	outputRelease(key);
}

void releaseAllOutputs()
{
	if (usbOutput != nullptr)
	{
		usbOutput->releaseAll();
	}
	if (usbMediaOutput != nullptr && isUSBConnected)
	{
		usbMediaOutput->release();
	}
	if (bleOutput != nullptr && bleOutput->isConnected())
	{
		bleOutput->releaseAll(); // also clears the BLE media keys
	}

	for (int k = 0; k < KEYBOARDHEIGHT; k++)
	{
		for (int i = 0; i < KEYBOARDWIDTH; i++)
		{
			SwitchLastState[k][i] = false;
			ActiveAction[k][i] = ACT_NONE;
		}
	}
	layerHeld = false;
	layerHidden = false;
}

void WorkingModeKeyboard(TFT_eSPI &tft, BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, bool volatile &isBLEConnected, bool volatile &isUSBConnected)
{
	// "Enable Keyboard" off: the keys are not sent (the FN key and the menu keep working)
	if (activeOutput == OutputNone || !KeyboardEnabled)
	{
		return;
	}

	for (int i = 0; i < KEYBOARDWIDTH; i++)
	{
		selectColumn(i);
		for (int k = 0; k < KEYBOARDHEIGHT; k++)
		{
			bool pressed = !digitalRead(ESwitch[k]);
			SwitchState[k][i] = pressed;

			if (pressed == SwitchLastState[k][i] || (millis() - Debounce[k][i]) <= (unsigned long)TiempoDebounce)
			{
				continue;
			}

			Debounce[k][i] = millis();
			SwitchLastState[k][i] = pressed;
			if (pressed)
			{
				onKeyDown(k, i);
			}
			else
			{
				onKeyUp(k, i);
			}
		}
	}
}

// Info/Help -> Info + Enter: firmware version (any menu key goes back to the submenu)
static bool showingInfo = false;

static void printVersionInfo(TFT_eSPI &tft)
{
	int x = General_Screen_display.x;
	int y = General_Screen_display.y;
	int w = tft.width();
	tft.fillRect(x, y, w - x, General_Screen_display.height, TFT_BLACK);

	tft.setTextSize(2);
	tft.setTextColor(TFT_WHITE, TFT_BLACK);
	tft.setCursor((w - tft.textWidth("ModernWood")) / 2, y + 4);
	tft.print("ModernWood");

	tft.setTextSize(1);
	String version = String("Version ") + FIRMWARE_VERSION;
	tft.setTextColor(TFT_GREEN, TFT_BLACK);
	tft.setCursor((w - tft.textWidth(version)) / 2, y + 26);
	tft.print(version);

	const char *hint = tr("Press any key", "Pulsa una tecla");
	tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
	tft.setCursor((w - tft.textWidth(hint)) / 2, y + 42);
	tft.print(hint);

	tft.setTextColor(TFT_WHITE);
}

void WorkingModeDisplay(TFT_eSPI &tft, BleKeyboard &bleKeyboard, USBHIDKeyboard &Keyboard, bool volatile &isBLEConnected, bool volatile &isUSBConnected)
{
	bool SwicthFastState;

	// Arrow keys
	for (int i = KeyMenuLeftCol; i < KEYBOARDWIDTH; i++)
	{
		selectColumn(i);
		for (int k = KeyMenuUpRow; k < KEYBOARDHEIGHT; k++)
		{
			int auxindex = -1;
			// Up arrow key
			if (i == KeyMenuUpCol && k == KeyMenuUpRow)
			{
				auxindex = ArrUp;
			}
			// Left arrow key
			if (i == KeyMenuLeftCol && k == KeyMenuLeftRow)
			{
				auxindex = ArrLeft;
			}
			// Down arrow key
			if (i == KeyMenuDownCol && k == KeyMenuDownRow)
			{
				auxindex = ArrDown;
			}
			// Right arrow key
			if (i == KeyMenuRightCol && k == KeyMenuRightRow)
			{
				auxindex = ArrRight;
			}
			// Other keys in this block (Del, empty positions) are not menu keys
			if (auxindex < 0)
			{
				continue;
			}

			SwicthFastState = !(digitalRead(ESwitch[k]));
			if (SwicthFastState && !KeysPressedConfigLast[auxindex] && (millis() - KeysPressedConfigDebounce[auxindex]) > TiempoDebounce)
			{
				KeysPressedConfigDebounce[auxindex] = millis();
				KeysPressedConfigLast[auxindex] = SwicthFastState;
				MenuPressed[auxindex] = true;
			}
			else if (!SwicthFastState && KeysPressedConfigLast[auxindex] && (millis() - KeysPressedConfigDebounce[auxindex]) > TiempoDebounce)
			{
				KeysPressedConfigDebounce[auxindex] = millis();
				KeysPressedConfigLast[auxindex] = SwicthFastState;
				MenuPressed[auxindex] = false;
			}
			KeysPressedConfig[auxindex] = SwicthFastState;
		}
	}

	// Enter key
	selectColumn(KeyMenuEnterCol);
	SwicthFastState = !(digitalRead(ESwitch[KeyMenuEnterRow]));
	if (SwicthFastState && !KeysPressedConfigLast[ArrEnter] && (millis() - KeysPressedConfigDebounce[ArrEnter]) > TiempoDebounce)
	{
		KeysPressedConfigDebounce[ArrEnter] = millis();
		KeysPressedConfigLast[ArrEnter] = SwicthFastState;
		MenuPressed[ArrEnter] = true;
	}
	else if (!SwicthFastState && KeysPressedConfigLast[ArrEnter] && (millis() - KeysPressedConfigDebounce[ArrEnter]) > TiempoDebounce)
	{
		KeysPressedConfigDebounce[ArrEnter] = millis();
		KeysPressedConfigLast[ArrEnter] = SwicthFastState;
		MenuPressed[ArrEnter] = false;
	}
	KeysPressedConfig[ArrEnter] = SwicthFastState;

	// ESC key
	selectColumn(KeyMenuEscCol);
	SwicthFastState = !(digitalRead(ESwitch[KeyMenuEscRow]));
	if (SwicthFastState && !KeysPressedConfigLast[ArrEsc] && (millis() - KeysPressedConfigDebounce[ArrEsc]) > TiempoDebounce)
	{
		KeysPressedConfigDebounce[ArrEsc] = millis();
		KeysPressedConfigLast[ArrEsc] = SwicthFastState;
		MenuPressed[ArrEsc] = true;
	}
	else if (!SwicthFastState && KeysPressedConfigLast[ArrEsc] && (millis() - KeysPressedConfigDebounce[ArrEsc]) > TiempoDebounce)
	{
		KeysPressedConfigDebounce[ArrEsc] = millis();
		KeysPressedConfigLast[ArrEsc] = SwicthFastState;
		MenuPressed[ArrEsc] = false;
	}
	KeysPressedConfig[ArrEsc] = SwicthFastState;

	// OPTION SELECTION

	bool changed_option = false;		 // Check if the option has changed (Main Menu)
	bool changed_option_subMenu = false; // Check if the option has changed (Sub Menu)
	bool config_option_selected = false; // Check if the option is selected to be configured
	int old_option_selected = option_selected;

	// The version screen is closed by any menu key (the key is only used for that)
	if (showingInfo && InMenu)
	{
		showingInfo = false;
	}
	if (showingInfo && (MenuPressed[ArrRight] || MenuPressed[ArrLeft] || MenuPressed[ArrDown] ||
						MenuPressed[ArrUp] || MenuPressed[ArrEnter] || MenuPressed[ArrEsc]))
	{
		MenuPressed[ArrRight] = MenuPressed[ArrLeft] = MenuPressed[ArrDown] = false;
		MenuPressed[ArrUp] = MenuPressed[ArrEnter] = MenuPressed[ArrEsc] = false;
		showingInfo = false;
		printGeneralDisplay(tft);
		printSubMenuOptionNumber(tft, option_selected, option_selected_submenu, true);
		return;
	}

	// if right arrow key is pressed
	if (MenuPressed[ArrRight])
	{
		if (InMenu)
		{
			option_selected = modulo_p((option_selected + 1), 6);
			changed_option = true;
		}
		else
		{
			ChangeConfig(option_selected, option_selected_submenu, changed_option_subMenu, true);
		}
		MenuPressed[ArrRight] = false;
	}

	// if left arrow key is pressed
	if (MenuPressed[ArrLeft])
	{
		if (InMenu)
		{
			option_selected = modulo_p((option_selected - 1), 6);
			changed_option = true;
		}
		else
		{
			ChangeConfig(option_selected, option_selected_submenu, changed_option_subMenu, false);
		}
		MenuPressed[ArrLeft] = false;
	}

	// if down arrow key is pressed
	if (MenuPressed[ArrDown])
	{
		if (InMenu)
		{
			option_selected = modulo_p((option_selected + 3), 6);
			changed_option = true;
		}
		else
		{
			option_selected_submenu = modulo_p((option_selected_submenu + 1), GetSizeSubMenu(option_selected));
			changed_option_subMenu = true;
		}
		MenuPressed[ArrDown] = false;
	}

	// if up arrow key is pressed
	if (MenuPressed[ArrUp])
	{
		if (InMenu)
		{
			option_selected = modulo_p((option_selected - 3), 6);
			changed_option = true;
		}
		else
		{
			option_selected_submenu = modulo_p((option_selected_submenu - 1), GetSizeSubMenu(option_selected));
			changed_option_subMenu = true;
		}
		MenuPressed[ArrUp] = false;
	}

	//  if up enter key is pressed
	if (MenuPressed[ArrEnter])
	{
		if (InMenu)
		{
			// Erase the screen of the menu only (Config menu is the first one)
			printGeneralDisplay(tft);
			changed_option_subMenu = true;
		}
		else if (option_selected == MenuInfoHelp && option_selected_submenu == _Info)
		{
			printVersionInfo(tft);
			showingInfo = true;
		}

		InMenu = false;
		MenuPressed[ArrEnter] = false;
	}

	// if up Esc key is pressed
	if (MenuPressed[ArrEsc])
	{
		if (!InMenu && !config_option_selected)
		{
			printGeneralDisplay(tft);
			// Repaint all the menu icons
			for (int i = 0; i < 6; i++)
			{
				printMenuOptionNumber(tft, i, false);
			}

			// Reset the menu
			option_selected = 0;
			option_selected_submenu = 0;
			changed_option = true;
			if (InSubConfig)
			{
				InSubConfig = false;
				option_selected_submenu = 0;
			}
			else
			{
				InMenu = true;
			}
		}
		else if (config_option_selected)
		{
			// A Option is selected and we need to go back to the menu
			config_option_selected = false;
		}
		MenuPressed[ArrEsc] = false;
	}

	// Print the last option in normal mode
	if (changed_option || changed_option_subMenu)
	{
		if (InMenu)
		{
			// Print the menu with the new option selected
			old_option_selected = printMenuOptionNumber(tft, old_option_selected, false);
			option_selected = printMenuOptionNumber(tft, option_selected, true);
		}
		else
		{
			// Print the menu with the new option selected
			old_option_selected = printSubMenuOptionNumber(tft, old_option_selected, option_selected_submenu, false);
			option_selected = printSubMenuOptionNumber(tft, option_selected, option_selected_submenu, true);

			// Set the configuration option selected
			ChangedConfig = true;
		}
	}
}

int printMenuOptionNumber(TFT_eSPI &tft, int _option_selected, bool is_inverted)
{
	int ret_option_selected = -1;
	switch (_option_selected)
	{
	// Push the inverted image of the option 1
	case MenuConfig:
		is_inverted ? printMenuConfigDisplayInverted(tft) : printMenuConfigDisplay(tft);
		ret_option_selected = MenuConfig;
		break;

	case MenuBrightness:
		is_inverted ? printMenuBrightnessDisplayInverted(tft) : printMenuBrightnessDisplay(tft);
		ret_option_selected = MenuBrightness;
		break;

	case MenuLeds:
		is_inverted ? printMenuLedsDisplayInverted(tft) : printMenuLedsDisplay(tft);
		ret_option_selected = MenuLeds;
		break;

	case MenuEnergy:
		is_inverted ? printMenuEnergyDisplayInverted(tft) : printMenuEnergyDisplay(tft);
		ret_option_selected = MenuEnergy;
		break;

	case MenuConnection:
		is_inverted ? printMenuConnectionDisplayInverted(tft) : printMenuConnectionDisplay(tft);
		ret_option_selected = MenuConnection;
		break;

	case MenuInfoHelp:
		is_inverted ? printMenuInfoHelpDisplayInverted(tft) : printMenuInfoHelpDisplay(tft);
		ret_option_selected = MenuInfoHelp;
		break;

	default:
		break;
	}
	return ret_option_selected;
}

int printSubMenuOptionNumber(TFT_eSPI &tft, int _option_selected, int _option_selected_submenu, bool is_inverted)
{
	if (_option_selected < 0 || _option_selected >= MENU_COUNT)
	{
		return _option_selected;
	}

	const SubMenuDef &menu = SUBMENUS[_option_selected];
	for (int i = 0; i < menu.size; i++)
	{
		// The selected option is printed inverted (white background and black text)
		bool inverted = (i == _option_selected_submenu && is_inverted);
		int y = Option_Value_Position_display.y + i * 10;
		int *var = (menu.vars != nullptr) ? menu.vars[i] : nullptr;

		tft.fillRect(General_Screen_display.x, y, tft.width() - General_Screen_display.x - 2, 7, inverted ? TFT_WHITE : TFT_BLACK);
		tft.setTextColor(inverted ? TFT_BLACK : TFT_WHITE);
		tft.setCursor(General_Screen_display.x, y);
		tft.print(isSpanish() ? menu.textES[i] : menu.text[i]);

		if (menu.types[i] == "rgb" && var != nullptr)
		{
			// The color is shown as a rectangle of that color
			tft.fillRect(Option_Value_Position_display.x, y, tft.width() - Option_Value_Position_display.x - 2, 7, *var);
		}
		else
		{
			// Values are right aligned, so long values (Leds mode names) fit
			String value = varToText(menu.types[i], var);
			tft.setCursor(tft.width() - 2 - tft.textWidth(value), y);
			tft.print(value);
		}
		tft.setTextColor(TFT_WHITE);
	}

	return _option_selected;
}

// Option 1
void printMenuConfigDisplay(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Config_display_image.x, Menu_Config_display_image.y);
	tft.pushImage(Menu_Config_display_image.x,
				  Menu_Config_display_image.y,
				  Menu_Config_display_image.width,
				  Menu_Config_display_image.height,
				  image_Menu_Config, 0);
}

// Inverted image of the option 1
void printMenuConfigDisplayInverted(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Config_display_image.x, Menu_Config_display_image.y);
	tft.pushImage(Menu_Config_display_image.x,
				  Menu_Config_display_image.y,
				  Menu_Config_display_image.width,
				  Menu_Config_display_image.height,
				  image_Menu_Config_Inverted, 0);
}

// Option 2
void printMenuBrightnessDisplay(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Brightness_display_image.x, Menu_Brightness_display_image.y);
	tft.pushImage(Menu_Brightness_display_image.x,
				  Menu_Brightness_display_image.y,
				  Menu_Brightness_display_image.width,
				  Menu_Brightness_display_image.height,
				  image_Menu_Brightness, 0);
}

// Inverted image of the option 2
void printMenuBrightnessDisplayInverted(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Brightness_display_image.x, Menu_Brightness_display_image.y);
	tft.pushImage(Menu_Brightness_display_image.x,
				  Menu_Brightness_display_image.y,
				  Menu_Brightness_display_image.width,
				  Menu_Brightness_display_image.height,
				  image_Menu_Brightness_Inverted, 0);
}

// Option 3
void printMenuLedsDisplay(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Leds_display_image.x, Menu_Leds_display_image.y);
	tft.pushImage(Menu_Leds_display_image.x,
				  Menu_Leds_display_image.y,
				  Menu_Leds_display_image.width,
				  Menu_Leds_display_image.height,
				  image_Menu_Leds, 0);
}

// Inverted image of the option 3
void printMenuLedsDisplayInverted(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Leds_display_image.x, Menu_Leds_display_image.y);
	tft.pushImage(Menu_Leds_display_image.x,
				  Menu_Leds_display_image.y,
				  Menu_Leds_display_image.width,
				  Menu_Leds_display_image.height,
				  image_Menu_Leds_Inverted, 0);
}

// Option 4
void printMenuEnergyDisplay(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Energy_display_image.x, Menu_Energy_display_image.y);
	tft.pushImage(Menu_Energy_display_image.x,
				  Menu_Energy_display_image.y,
				  Menu_Energy_display_image.width,
				  Menu_Energy_display_image.height,
				  image_Menu_Energy, 0);
}

// Inverted image of the option 4
void printMenuEnergyDisplayInverted(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Energy_display_image.x, Menu_Energy_display_image.y);
	tft.pushImage(Menu_Energy_display_image.x,
				  Menu_Energy_display_image.y,
				  Menu_Energy_display_image.width,
				  Menu_Energy_display_image.height,
				  image_Menu_Energy_Inverted, 0);
}

// Option 5
void printMenuConnectionDisplay(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Connection_display_image.x, Menu_Connection_display_image.y);
	tft.pushImage(Menu_Connection_display_image.x,
				  Menu_Connection_display_image.y,
				  Menu_Connection_display_image.width,
				  Menu_Connection_display_image.height,
				  image_Menu_Connectivity, 0);
}

// Inverted image of the option 5
void printMenuConnectionDisplayInverted(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Connection_display_image.x, Menu_Connection_display_image.y);
	tft.pushImage(Menu_Connection_display_image.x,
				  Menu_Connection_display_image.y,
				  Menu_Connection_display_image.width,
				  Menu_Connection_display_image.height,
				  image_Menu_Connectivity_Inverted, 0);
}

// Option 6
void printMenuInfoHelpDisplay(TFT_eSPI &tft)
{
	tft.setCursor(Menu_InfoHelp_display_image.x, Menu_InfoHelp_display_image.y);
	tft.pushImage(Menu_InfoHelp_display_image.x,
				  Menu_InfoHelp_display_image.y,
				  Menu_InfoHelp_display_image.width,
				  Menu_InfoHelp_display_image.height,
				  image_Menu_InfoHelp, 0);
}

// Inverted image of the option 6
void printMenuInfoHelpDisplayInverted(TFT_eSPI &tft)
{
	tft.setCursor(Menu_InfoHelp_display_image.x, Menu_InfoHelp_display_image.y);
	tft.pushImage(Menu_InfoHelp_display_image.x,
				  Menu_InfoHelp_display_image.y,
				  Menu_InfoHelp_display_image.width,
				  Menu_InfoHelp_display_image.height,
				  image_Menu_InfoHelp_Inverted, 0);
}

void printGeneralDisplay(TFT_eSPI &tft)
{
	tft.setCursor(Menu_Config_display_image.x, Menu_Config_display_image.y);
	tft.fillRect(General_Screen_display.x, General_Screen_display.y, General_Screen_display.width, General_Screen_display.height, TFT_BLACK);
}

// ################################################## UTILS ##################################################
// Transform the variables into Text, Char to String, int to String, RGB to String and bool to True or False String
String varToText(String varType, int *var)
{
	String ret = "";
	if (varType == "none")
	{
		return "+";
	}
	if (var == nullptr)
	{
		return ret;
	}

	// Check the type of the variable it can be "bool", "int", "rgb", "ledmode", "language" or "none"
	if (varType == "bool")
	{
		// Check if var is true or false
		if (*var)
		{
			ret = tr("True", "Si");
		}
		else
		{
			ret = tr("False", "No");
		}
	}
	else if (varType == "int")
	{
		ret = String(*var);
	}
	else if (varType == "rgb")
	{
		RGB temp;
		temp.color = *var;
		temp.CalculateRGB();
		ret = String(temp.r) + "," + String(temp.g) + "," + String(temp.b);
	}
	else if (varType == "bleslot")
	{
		ret = String(*var + 1);
	}
	else if (varType == "ledmode")
	{
		static const char *names[LedsModeCount] = {"Color", "White", "Rainbow", "Reactive", "Breathing", "Battery"};
		static const char *namesES[LedsModeCount] = {"Color", "Blanco", "Arcoiris", "Reactivo", "Respirar", "Bateria"};
		ret = (*var >= 0 && *var < LedsModeCount) ? (isSpanish() ? namesES[*var] : names[*var]) : String(*var);
	}
	else if (varType == "language")
	{
		if (*var == 0)
		{
			ret = "ENG";
		}
		else
		{
			ret = "ES";
		}
	}

	return ret;
}

// Returns the size of the submenu depending on the menu selected
int GetSizeSubMenu(int Menu)
{
	if (Menu < 0 || Menu >= MENU_COUNT)
	{
		return 0;
	}
	return SUBMENUS[Menu].size;
}

// Function to change the parameters of the configuration
void ChangeConfig(int Menu, int SubMenu, bool &changed_option_subMenu, bool right)
{
	if (Menu < 0 || Menu >= MENU_COUNT || SubMenu < 0 || SubMenu >= SUBMENUS[Menu].size)
	{
		return;
	}

	ChangeVar(SUBMENUS[Menu].types[SubMenu], getOptionVar(Menu, SubMenu), changed_option_subMenu, right);

	if (Menu == MenuBrightness)
	{
		displayChanged = true;
	}
	else if (Menu == MenuConnection)
	{
		connectionChanged = true;
	}

	// Apply the changes
	ApplyChanges(Menu, SubMenu);
}

void ChangeVar(String varType, int *var, bool &changed_option_subMenu, bool right)
{
	// Options without a variable (Info/Help...) have nothing to change
	if (var == nullptr)
	{
		return;
	}

	// Bool variable: True to False and False to True
	if (varType == "bool")
	{
		*var = !*var;
		changed_option_subMenu = true;
	}

	// Int variable: Increase the value
	else if (varType == "int")
	{
		if (right)
		{
			*var = modulo_p((*var + 1), 101);
		}
		else
		{
			*var = modulo_p((*var - 1), 101);
		}
		changed_option_subMenu = true;
	}

	// RGB variable: Increase the value
	else if (varType == "rgb")
	{
		if (right)
		{
			// Using HSV
			LedsColor.h += 0.01;
			if (LedsColor.h >= 1.0)
			{
				LedsColor.h -= 1.0;
			}
			LedsColor.hsvToRgb();
			LedsColor.CalculateColor();
		}
		else
		{
			// Using HSV
			LedsColor.h -= 0.01;
			if (LedsColor.h < 0.0)
			{
				LedsColor.h += 1.0;
			}
			LedsColor.hsvToRgb();
			LedsColor.CalculateColor();
		}
		changed_option_subMenu = true;
	}

	// Bluetooth device slot: 1 / 2 / 3
	else if (varType == "bleslot")
	{
		*var = modulo_p((*var + (right ? 1 : -1)), BLE_DEVICE_SLOTS);
		changed_option_subMenu = true;
	}

	// Leds mode: Color / White / Rainbow
	else if (varType == "ledmode")
	{
		*var = modulo_p((*var + (right ? 1 : -1)), LedsModeCount);
		changed_option_subMenu = true;
	}

	// language variable : Change the language
	else if (varType == "language")
	{
		if (right)
		{
			*var = modulo_p((*var + 1), 2);
		}
		else
		{
			*var = modulo_p((*var - 1), 2);
		}
		changed_option_subMenu = true;
	}
}

// Apply the changes of the configuration selected that have been changed
void ApplyChanges(int Menu, int SubMenu)
{
	if ((Menu == MenuBrightness && SubMenu == _BrightnessLeds) || (Menu == MenuLeds))
	{
		showStaticLedsColor();
		ledsDirty = true; // The white mode is repainted from the loop
	}

	if (Menu == 5 && SubMenu == _DefaultConfig && configurationReseted)
	{
		// Reset the configurationReseted variable
		configurationModernWood.begin("MWConfig", false);
		configurationModernWood.clear();
		configurationModernWood.end();
		// The keymap and the Right Ctrl layer go back to the defaults too (the macros are kept)
		resetKeymaps();
		saveKeymaps();
		// Reset the board
		ESP.restart();
	}
	else if (Menu == 5 && SubMenu == _DefaultConfig)
	{
		configurationReseted = true;
	}
	else if (Menu == MenuInfoHelp && SubMenu == _UpdateMode)
	{
		enterUpdateMode();
	}

	if (Menu == MenuConfig && SubMenu == _EnableKeyboardOption && !KeyboardEnabled)
	{
		releaseAllOutputs();
	}
}

void rainbowEffect(Adafruit_NeoPixel &leds)
{
	static unsigned long lastUpdate = 0;
	unsigned long now = millis();
	float hueStep = 1.0 / NUMBER_OF_LEDS;
	float speed = LedsSpeed / 50000.0;		   // Ajusta la velocidad
	float brightness = LedsBrightness / 100.0; // Ajusta el brillo

	if (now - lastUpdate > 20)
	{ // Actualizar cada 20ms
		lastUpdate = now;
		for (int i = 0; i < leds.numPixels(); i++)
		{
			float hue = fmod(now * speed + i * hueStep, 1.0);
			RGB color(hue, 1.0, brightness); // Hue, Saturation, Brightness
			leds.setPixelColor(i, leds.Color(color.r, color.g, color.b));
		}
		ledsShow();
	}
}

void enterUpdateMode()
{
	// Do not leave keys pressed in the PC
	releaseAllOutputs();

	// Let the user know why the keyboard stops working (RESET button exits this mode)
	analogWrite(BLK_SCREEN, 255);
	printGeneralDisplay(tft);
	tft.setTextColor(TFT_WHITE, TFT_BLACK);
	tft.setCursor(General_Screen_display.x + 2, General_Screen_display.y + 6);
	tft.print(tr("UPDATE MODE", "MODO ACTUALIZAR"));
	tft.setCursor(General_Screen_display.x + 2, General_Screen_display.y + 20);
	tft.print(tr("Ready to flash via USB", "Listo para flashear"));
	tft.setCursor(General_Screen_display.x + 2, General_Screen_display.y + 34);
	tft.print(tr("Press RESET to exit", "RESET para salir"));
	delay(300);

	// Switch the USB back to the internal USB-Serial-JTAG and reboot into the ROM download mode
	usb_persist_restart(RESTART_BOOTLOADER);
}

void exitModule()
{
	inExternalFunctionMode = false;
	executingCustomFunction = false;
	actualFunctionRow = 0;
	actualFunctionCol = 0;
}