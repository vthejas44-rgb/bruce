#include "cli.h"
#include "badusb_commands.h"
#include "core/sd_functions.h"
#include "crypto_commands.h"
#include "gpio_commands.h"
#include "interpreter_commands.h"
#include "ir_commands.h"
#include "led_commands.h"
#include "power_commands.h"
#include "rf_commands.h"
#include "rfid_commands.h"
#include "screen_commands.h"
#include "settings_commands.h"
#include "sound_commands.h"
#include "storage_commands.h"
#include "util_commands.h"
#include "wifi_commands.h"
#include "wire_commands.h"
#include <globals.h>

void cliErrorCallback(cmd_error *e) {
    CommandError cmdError(e); // Create wrapper object

    serialDevice->print("ERROR: ");
    serialDevice->println(cmdError.toString());

    if (cmdError.hasCommand()) {
        serialDevice->print("Did you mean \"");
        serialDevice->print(cmdError.getCommand().toString());
        serialDevice->println("\"?");
    }
}

SerialCli::SerialCli() { setup(); }

void SerialCli::setup() {
    _cli.setOnError(cliErrorCallback);

    createCryptoCommands(&_cli);
    createGpioCommands(&_cli);
#if !defined(BRUCE_WIFI_BLE_ONLY)
    createIrCommands(&_cli);
#endif
    createPowerCommands(&_cli);
#if !defined(BRUCE_WIFI_BLE_ONLY)
    createRfCommands(&_cli);
    createRfidCommands(&_cli);
#endif
    createSettingsCommands(&_cli);
    createStorageCommands(&_cli);
    createUtilCommands(&_cli);
    createWifiCommands(&_cli);

#if !defined(LITE_VERSION) && !defined(BRUCE_WIFI_BLE_ONLY)
    createWireCommands(&_cli);
#endif

#ifdef USB_as_HID
    createBadUsbCommands(&_cli);
#endif
#if !defined(LITE_VERSION) && !defined(DISABLE_INTERPRETER)
    createInterpreterCommands(&_cli);
#endif
#ifndef USE_DUMMY_TFT
    createScreenCommands(&_cli);
#endif
#ifdef HAS_RGB_LED
    createLedCommands(&_cli);
#endif
    createSoundCommands(&_cli);
}
