#include "core/powerSave.h"
#include "hal/device.h"
#include "hal/inputs/buttons.h"
#include <globals.h>
#include <interface.h>

#define BOOT_BTN 0

static DeviceButtons buttonsCfg() {
    DeviceButtons cfg;
    cfg.btn1 = BOOT_BTN;
    cfg.pullup = true;
    return cfg;
}

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description:   initial setup for ESP32 + 1.3" I2C OLED (SH1106 128x64)
***************************************************************************************/
void _setup_gpio() {
    bruceConfigPins.i2c_bus = {(gpio_num_t)21, (gpio_num_t)22}; // sda, scl
    bruceConfigPins.irTx = 4;
    bruceConfigPins.irRx = 2;
    bruceConfigPins.rfTx = 25;
    bruceConfigPins.rfRx = 26;
    bruceConfigPins.rotation = 0;
    bruceConfigPins.uart_bus = {(gpio_num_t)16, (gpio_num_t)17};   // rx, tx (UART2)
    Serial2.begin(115200, SERIAL_8N1, 16, 17);
    bruceConfigPins.gps_bus = {(gpio_num_t)16, (gpio_num_t)17};    // rx, tx
    bruceConfigPins.badusb_bus = {(gpio_num_t)16, (gpio_num_t)17}; // rx, tx (CH9329)

    // Default VSPI bus (SCK=18, MISO=19, MOSI=23, CS=5)
    bruceConfigPins.outer_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5};
    bruceConfigPins.PN532_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5};
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5, (gpio_num_t)27, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,gdo0,gdo2
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5, (gpio_num_t)27, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,ce,-

    hal_buttons_init(buttonsCfg(), 1);
}

void _post_setup_gpio() {
    // Force high-contrast colors so 1-bit OLED rendering doesn't dither text into dots
    bruceConfig.priColor = 0xFFFF;
    bruceConfig.secColor = 0x07FF;
    bruceConfig.bgColor = 0x0000;
    bruceConfig.mainMenuStyle = MAIN_MENU_LIST;

    // Set SH1106 contrast to maximum (255)
    if (tft.native()) tft.native()->setBrightness(255);
}

void _setBrightness(uint8_t brightval) {
    if (!tft.native()) return;
    if (brightval > 100) brightval = 100;
    uint8_t level = static_cast<uint8_t>((static_cast<uint16_t>(brightval) * 255) / 100);
    tft.native()->setBrightness(level);
}

void InputHandler(void) { hal_buttons_poll_1(buttonsCfg()); }

void powerOff() {}

void checkReboot() {}
