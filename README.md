# Bruce ESP32 Dual-Board Setup (ESP A + ESP B)

This workspace contains a dual-ESP32 setup:
- **`firmware/` (ESP A):** Customized Bruce 1.17 firmware (`esp32-oled`) for a 4MB ESP32-WROOM-32 with a 1.3" I2C OLED (`SH1106` 128×64), trimmed to **Wi-Fi, BLE, Files, and Config**, with **UART2 (`Serial2`)** CLI input enabled alongside USB `Serial`.
- **`esp-b-bridge/` (ESP B):** Standalone `esp32dev` firmware that hosts a **fixed-channel Wi-Fi AP (Channel 6)** and a lightweight WebUI bridged over UART2 (`115200` baud, 8N1) to ESP A so your browser never disconnects when ESP A switches Wi-Fi/BLE modes.

---

## 1. Wiring

### A. 1.3" I2C OLED (`SH1106`, `0x3C`) → ESP A
| OLED Pin | ESP A Pin |
|---|---|
| `VCC` | `3.3V` |
| `GND` | `GND` |
| `SCL` | `GPIO 22` |
| `SDA` | `GPIO 21` |

### B. ESP B ↔ ESP A (UART2 Bridge)
> **Important:** Keep `GPIO 16`, `GPIO 17`, and `GND` **disconnected** between ESP A and ESP B whenever flashing either board over USB.

| ESP B | ↔ | ESP A |
|---|---|---|
| `GPIO 17` (TX2) | → | `GPIO 16` (RX2) |
| `GPIO 16` (RX2) | ← | `GPIO 17` (TX2) |
| `GND` | ↔ | `GND` |

---

## 2. How to Use

### Option 1: Control via ESP B WebUI (Recommended)
1. Wire ESP A and ESP B together (after flashing) and power both boards.
2. On your phone or laptop, connect to the Wi-Fi network:
   - **SSID:** `ESP-Bridge`
   - **Password:** `12345678`
   - **Channel:** `6` (fixed)
3. Open **`http://192.168.4.1`** in your browser.
4. Use the quick buttons (`info`, `free`, `help`, `uptime`, `nav up`, `nav down`, `nav sel`, `nav esc`) or type any Bruce CLI command into the input box and click **Send**. Output from ESP A appears live in the UART2 log viewer.

### Option 2: Control Directly on ESP A (`BOOT` Button)
ESP A's built-in `BOOT` button (`GPIO 0`) is mapped as a 1-button navigator:
- **Single short press:** Next
- **Double short press:** Previous
- **Long press (~0.6s):** Select / OK
- **Extra-long press (~1.2s):** Back / Escape

*(If you ever open ESP A's built-in WebUI directly: SSID `BruceNet` / password `brucenet`, URL `http://172.0.0.1`, login `admin` / `bruce`.)*

---

## 3. Build, Flash & Serial Monitor Commands

> **Linux note:** Make sure your user is in the `dialout` group (`sudo usermod -aG dialout $USER`, then log out and back in) to access `/dev/ttyUSB0`.

### ESP A (`firmware/` — `esp32-oled`)
- **Build & flash:**
  ```bash
  /home/thejas/.platformio/penv/bin/pio run -d "firmware" -e esp32-oled -t upload --upload-port /dev/ttyUSB0
  ```
- **Serial monitor (`115200` baud):**
  ```bash
  /home/thejas/.platformio/penv/bin/pio device monitor -p /dev/ttyUSB0 -b 115200
  ```
- **Quick serial test commands:** `info`, `free`, `help`
- **If a new ESP32 clone loops on `try 0x4008059c` after flashing:** Flash the merged binary directly in `dout` mode at `115200` baud (holding `BOOT` while plugging in USB if auto-reset fails):
  ```bash
  /home/thejas/.platformio/penv/bin/esptool --chip esp32 --port /dev/ttyUSB0 --baud 115200 write-flash --flash-mode dout 0x0 firmware/Bruce-esp32-oled.bin
  ```

### ESP B (`esp-b-bridge/` — `esp32dev`)
- **Build & flash:**
  ```bash
  /home/thejas/.platformio/penv/bin/pio run -d "esp-b-bridge" -e esp32dev -t upload --upload-port /dev/ttyUSB0
  ```
- **Serial monitor (`115200` baud):**
  ```bash
  /home/thejas/.platformio/penv/bin/pio device monitor -p /dev/ttyUSB0 -b 115200
  ```

---

## 4. Key Customizations Applied
- **ESP A OLED & Menu:** `boards/esp32-oled/esp32-oled.ini` & `interface.cpp` (`Panel_SH110x` over `Bus_I2C`, `MAIN_MENU_LIST`, `-DFP=1 -DFM=1 -DFG=1`, high-contrast `0xFFFF`/`0x0000`, max brightness `255`, horizontal scrolling via `displayScrollingText()`).
- **ESP A RAM/Radio Fixes:** `RADIO_BLE_MIN_DMA_BLOCK` set to `15 * 1024` in `firmware/src/core/radio_mem.h`, WebUI/Wi-Fi cleanly stopped before BLE init, unused modules stripped via `-DBRUCE_WIFI_BLE_ONLY=1` and `-DDISABLE_INTERPRETER=1`.
- **ESP A UART2 CLI:** `Serial2` (`115200` 8N1, `RX=16`, `TX=17`) handled alongside USB `Serial` in `firmware/src/core/serialcmds.cpp`.
