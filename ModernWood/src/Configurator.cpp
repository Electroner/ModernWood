#include <ModernWood.h>
#include <Configurator.h>

static USBHIDVendor *cfgVendor = nullptr;

// Macro being received in chunks
static MacroEvent pendingMacro[MACRO_MAX_EVENTS];

void configuratorInit(USBHIDVendor &vendor)
{
    cfgVendor = &vendor;
    vendor.setRxBufferSize(CFG_PACKET_SIZE * 8);
}

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = v & 0xFF;
    p[1] = v >> 8;
}

static uint16_t get16(const uint8_t *p)
{
    return p[0] | (p[1] << 8);
}

static void put32(uint8_t *p, int32_t v)
{
    for (int i = 0; i < 4; i++)
    {
        p[i] = (v >> (8 * i)) & 0xFF;
    }
}

static int32_t get32(const uint8_t *p)
{
    return (int32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24));
}

static uint8_t typeCode(const String &type)
{
    if (type == "bool")
        return CFG_TYPE_BOOL;
    if (type == "int")
        return CFG_TYPE_INT;
    if (type == "rgb")
        return CFG_TYPE_RGB;
    if (type == "ledmode")
        return CFG_TYPE_LEDMODE;
    if (type == "language")
        return CFG_TYPE_LANGUAGE;
    if (type == "bleslot")
        return CFG_TYPE_BLESLOT;
    return CFG_TYPE_NONE;
}

static void handle(const uint8_t *req, uint8_t *resp)
{
    uint8_t cmd = req[1];
    resp[0] = CFG_MAGIC;
    resp[1] = cmd;
    resp[2] = CFG_OK;
    uint8_t *data = resp + 3;

    switch (cmd)
    {
    case CMD_HELLO:
        data[0] = CFG_PROTOCOL_VERSION;
        data[1] = KEYBOARDHEIGHT;
        data[2] = KEYBOARDWIDTH;
        data[3] = LAYER_KEY;
        data[4] = MACRO_SLOTS;
        put16(data + 5, MACRO_MAX_EVENTS);
        data[7] = LedsModeCount;
        data[8] = MENU_COUNT;
        strncpy((char *)data + 9, FIRMWARE_VERSION, CFG_PACKET_SIZE - 3 - 9 - 1);
        break;

    case CMD_GET_ROW:
    {
        uint8_t map = req[2], row = req[3];
        if (map > 1 || row >= KEYBOARDHEIGHT)
        {
            resp[2] = CFG_ERROR;
            break;
        }
        data[0] = map;
        data[1] = row;
        memcpy(data + 2, map == 0 ? KeyMap[row] : LayerMap[row], KEYBOARDWIDTH);
        break;
    }

    case CMD_SET_ROW:
    {
        uint8_t map = req[2], row = req[3];
        if (map > 1 || row >= KEYBOARDHEIGHT)
        {
            resp[2] = CFG_ERROR;
            break;
        }
        // Nothing may stay pressed with the old meaning
        releaseAllOutputs();
        memcpy(map == 0 ? KeyMap[row] : LayerMap[row], req + 4, KEYBOARDWIDTH);
        saveKeymaps();
        break;
    }

    case CMD_RESET_MAPS:
        releaseAllOutputs();
        resetKeymaps();
        saveKeymaps();
        break;

    case CMD_GET_MACRO:
    {
        uint8_t slot = req[2];
        uint16_t first = get16(req + 3);
        if (slot >= MACRO_SLOTS)
        {
            resp[2] = CFG_ERROR;
            break;
        }
        uint16_t total = macroLength(slot);
        const MacroEvent *events = macroEvents(slot);
        uint8_t maxPerPacket = (CFG_PACKET_SIZE - 3 - 6) / sizeof(MacroEvent);
        uint8_t n = 0;
        if (first < total)
        {
            n = min<uint16_t>(maxPerPacket, total - first);
        }
        data[0] = slot;
        put16(data + 1, total);
        put16(data + 3, first);
        data[5] = n;
        memcpy(data + 6, events + first, n * sizeof(MacroEvent));
        break;
    }

    case CMD_SET_MACRO:
    {
        uint8_t slot = req[2];
        uint16_t total = get16(req + 3);
        uint16_t first = get16(req + 5);
        uint8_t n = req[7];
        if (slot >= MACRO_SLOTS || total > MACRO_MAX_EVENTS || first + n > total ||
            8 + n * sizeof(MacroEvent) > CFG_PACKET_SIZE)
        {
            resp[2] = CFG_ERROR;
            break;
        }
        memcpy(pendingMacro + first, req + 8, n * sizeof(MacroEvent));
        if (first + n == total && !macroSet(slot, pendingMacro, total))
        {
            resp[2] = CFG_ERROR;
        }
        break;
    }

    case CMD_GET_MENU:
    {
        int menu = req[2];
        if (menu >= MENU_COUNT)
        {
            resp[2] = CFG_ERROR;
            break;
        }
        const SubMenuDef &def = SUBMENUS[menu];
        data[0] = menu;
        data[1] = def.size;
        uint8_t *p = data + 2;
        for (int i = 0; i < def.size && (p + 5) <= resp + CFG_PACKET_SIZE; i++)
        {
            int *var = getMenuOptionVar(menu, i);
            p[0] = var ? typeCode(def.types[i]) : CFG_TYPE_NONE;
            put32(p + 1, var ? *var : 0);
            p += 5;
        }
        break;
    }

    case CMD_SET_SETTING:
    {
        int value = get32(req + 4);
        resp[2] = setSettingFromConfigurator(req[2], req[3], value);
        int *var = getMenuOptionVar(req[2], req[3]);
        put32(data, var ? *var : 0);
        break;
    }

    default:
        resp[2] = CFG_UNKNOWN_COMMAND;
        break;
    }
}

void configuratorPoll()
{
    if (cfgVendor == nullptr || cfgVendor->available() < CFG_PACKET_SIZE)
    {
        return;
    }

    uint8_t req[CFG_PACKET_SIZE];
    uint8_t resp[CFG_PACKET_SIZE];
    cfgVendor->read(req, CFG_PACKET_SIZE);
    if (req[0] != CFG_MAGIC)
    {
        // Out of sync: drop everything pending, the configurator retries
        uint8_t trash[CFG_PACKET_SIZE];
        while (cfgVendor->available() > 0)
        {
            cfgVendor->read(trash, sizeof(trash));
        }
        return;
    }

    memset(resp, 0, sizeof(resp));
    handle(req, resp);
    cfgVendor->write(resp, CFG_PACKET_SIZE);
}
