// uncomment the following line to use NimBLE library
#define USE_NIMBLE

#ifndef ESP32_BLE_KEYBOARD_H
#define ESP32_BLE_KEYBOARD_H
#include "sdkconfig.h"
#if defined(CONFIG_BT_ENABLED)

#if defined(USE_NIMBLE)

#include "NimBLECharacteristic.h"
#include "NimBLEHIDDevice.h"

#define BLEDevice NimBLEDevice
#define BLEServerCallbacks NimBLEServerCallbacks
#define BLECharacteristicCallbacks NimBLECharacteristicCallbacks
#define BLEHIDDevice NimBLEHIDDevice
#define BLECharacteristic NimBLECharacteristic
#define BLEAdvertising NimBLEAdvertising
#define BLEServer NimBLEServer

#else

#include "BLEHIDDevice.h"
#include "BLECharacteristic.h"

#endif // USE_NIMBLE

#include "Print.h"

#define BLE_KEYBOARD_VERSION "0.0.4"
#define BLE_DEVICE_SLOTS 3
#define BLE_KEYBOARD_VERSION_MAJOR 0
#define BLE_KEYBOARD_VERSION_MINOR 0
#define BLE_KEYBOARD_VERSION_REVISION 4

typedef uint8_t MediaKeyReport[2];

//  Low level key report: up to 6 keys and shift, ctrl etc at once
typedef struct
{
	uint8_t modifiers;
	uint8_t reserved;
	uint8_t keys[6];
} KeyReportBle;

const MediaKeyReport KEY_MEDIA_NEXT_TRACK = {1, 0};
const MediaKeyReport KEY_MEDIA_PREVIOUS_TRACK = {2, 0};
const MediaKeyReport KEY_MEDIA_STOP = {4, 0};
const MediaKeyReport KEY_MEDIA_PLAY_PAUSE = {8, 0};
const MediaKeyReport KEY_MEDIA_MUTE = {16, 0};
const MediaKeyReport KEY_MEDIA_VOLUME_UP = {32, 0};
const MediaKeyReport KEY_MEDIA_VOLUME_DOWN = {64, 0};
const MediaKeyReport KEY_MEDIA_WWW_HOME = {128, 0};
const MediaKeyReport KEY_MEDIA_LOCAL_MACHINE_BROWSER = {0, 1}; // Opens "My Computer" on Windows
const MediaKeyReport KEY_MEDIA_CALCULATOR = {0, 2};
const MediaKeyReport KEY_MEDIA_WWW_BOOKMARKS = {0, 4};
const MediaKeyReport KEY_MEDIA_WWW_SEARCH = {0, 8};
const MediaKeyReport KEY_MEDIA_WWW_STOP = {0, 16};
const MediaKeyReport KEY_MEDIA_WWW_BACK = {0, 32};
const MediaKeyReport KEY_MEDIA_CONSUMER_CONTROL_CONFIGURATION = {0, 64}; // Media Selection
const MediaKeyReport KEY_MEDIA_EMAIL_READER = {0, 128};

class BleKeyboard : public Print, public BLEServerCallbacks, public BLECharacteristicCallbacks
{
private:
	BLEHIDDevice *hid;
	BLECharacteristic *inputKeyboard;
	BLECharacteristic *outputKeyboard;
	BLECharacteristic *inputMediaKeys;
	BLEAdvertising *advertising;
	KeyReportBle _keyReport;
	MediaKeyReport _mediaKeyReport;
	std::string deviceName;
	std::string deviceManufacturer;
	uint8_t batteryLevel;
	bool connected = false;
	bool started = false;
	uint8_t slot = 0; // Device slot (0..BLE_DEVICE_SLOTS-1): each one has its own address and pairing

	// Reports are queued and sent from task() spaced _delay_ms, so typing never blocks the key scanning
	struct QueuedReport
	{
		uint8_t media; // 0 keyboard report, 1 media report
		uint8_t data[sizeof(KeyReportBle)];
	};
	static const uint8_t QUEUE_SIZE = 64;
	QueuedReport queue[QUEUE_SIZE];
	volatile uint8_t queueHead = 0;
	volatile uint8_t queueTail = 0;
	uint64_t lastSendUs = 0;
	void enqueue(bool media, const uint8_t *data, size_t len);
	bool sendNext(bool wait);
	void clearQueue();
	volatile uint8_t _leds = 0; // Caps Lock / Num Lock... state sent by the host
	uint32_t _delay_ms = 7;
	void delay_ms(uint64_t ms);

	uint16_t vid = 0x05ac;
	uint16_t pid = 0x820a;
	uint16_t version = 0x0210;

public:
	BleKeyboard(std::string deviceName = "ESP32 Keyboard", std::string deviceManufacturer = "Espressif", uint8_t batteryLevel = 100);
	void begin(void);
	void end(void);
	void sendReport(KeyReportBle *keys);
	void sendReport(MediaKeyReport *keys);
	size_t press(uint8_t k);
	size_t press(const MediaKeyReport k);
	size_t release(uint8_t k);
	size_t release(const MediaKeyReport k);
	size_t write(uint8_t c);
	size_t write(const MediaKeyReport c);
	size_t write(const uint8_t *buffer, size_t size);
	void releaseAll(void);
	bool isConnected(void);
	void setBatteryLevel(uint8_t level);
	uint8_t getLeds(void) { return _leds; }
	void setName(std::string deviceName);
	void setDelay(uint32_t ms);

	// Sends the queued reports (call it often, from the main loop)
	void task(void);
	bool isStarted(void) { return started; }
	// Must be called with the keyboard stopped (end) or before begin
	void setSlot(uint8_t newSlot);
	uint8_t getSlot(void) { return slot; }

	void set_vendor_id(uint16_t vid);
	void set_product_id(uint16_t pid);
	void set_version(uint16_t version);

protected:
	virtual void onStarted(BLEServer *pServer){};
	virtual void onConnect(BLEServer *pServer) override;
	virtual void onDisconnect(BLEServer *pServer) override;
	virtual void onWrite(BLECharacteristic *me) override;
};

#endif // CONFIG_BT_ENABLED
#endif // ESP32_BLE_KEYBOARD_H