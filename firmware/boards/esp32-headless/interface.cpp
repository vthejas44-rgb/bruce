#include "core/powerSave.h"
#include <interface.h>

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description:   initial setup for the headless ESP32 device
***************************************************************************************/
void _setup_gpio() {
    bruceConfigPins.i2c_bus = {(gpio_num_t)21, (gpio_num_t)22}; // sda, scl
    bruceConfigPins.irTx = 4;
    bruceConfigPins.irRx = 2;
    bruceConfigPins.rfTx = 25;
    bruceConfigPins.rfRx = 26;
    bruceConfigPins.rotation = 1;
    bruceConfigPins.uart_bus = {(gpio_num_t)16, (gpio_num_t)17};   // rx, tx (UART2)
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

    // No screen on this module: start WebUI automatically (Serial CLI is also active).
    bruceConfig.startupApp = "WebUI";
}

void _setBrightness(uint8_t brightval) {}

void InputHandler(void) {}

void powerOff() {}

void checkReboot() {}
