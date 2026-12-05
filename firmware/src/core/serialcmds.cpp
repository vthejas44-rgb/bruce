#include "serialcmds.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "utils.h"
#include <globals.h>

QueueHandle_t cmdQueue = nullptr;
QueueHandle_t rspQueue = nullptr;
TaskHandle_t serialcmdsTaskHandle;

struct CmdPacket {
    char text[512]; // command size
};
bool parseSerialCommand(const String &command, bool waitForResponse) {
    if (!cmdQueue || !rspQueue) {
        Serial.println("Command or response queue not initialized");
        return false;
    }
    CmdPacket packet;
    memset(&packet, 0, sizeof(packet));
    strncpy(packet.text, command.c_str(), sizeof(packet.text) - 1);

    // Enqueue the command packet for processing
    if (xQueueSend(cmdQueue, &packet, 0) != pdTRUE) {
        Serial.println("Failed to send command to queue");
        return false;
    }
    if (!waitForResponse) { return true; }
    // Wait for the response
    bool result;
    if (xQueueReceive(rspQueue, &result, pdMS_TO_TICKS(20))) { return result; }
    Serial.println("Failed to receive command response");
    return false;
}

#ifdef ENABLE_UART2_CLI
class DualSerialStream : public Stream {
public:
    size_t write(uint8_t c) override {
        Serial.write(c);
        return Serial2.write(c);
    }
    size_t write(const uint8_t *buffer, size_t size) override {
        Serial.write(buffer, size);
        return Serial2.write(buffer, size);
    }
    int available() override { return Serial.available(); }
    int read() override { return Serial.read(); }
    int peek() override { return Serial.peek(); }
    void flush() override {
        Serial.flush();
        Serial2.flush();
    }
};
static DualSerialStream dualSerial;
#endif

void handleSerialCommands(SerialCli &serialCli) {
    CmdPacket packet;
    if (cmdQueue && rspQueue) {
        if (xQueueReceive(cmdQueue, &packet, 0) == pdTRUE) {
            bool result = serialCli.parse(String(packet.text));
            xQueueSend(rspQueue, &result, 0);
            Serial.println("COMMAND: " + String(packet.text));
            Serial.printf("[CLI] Result: %s\n", result ? "TRUE" : "FALSE");
        }
    }
#ifdef ENABLE_UART2_CLI
    if (Serial2.available()) {
        String cmd_str = Serial2.readStringUntil('\n');
        cmd_str.trim();
        if (cmd_str.length() > 0) {
            Stream *prevOut = USBserial.getSerialOutput();
            USBserial.setSerialOutput(&dualSerial);
            Serial.println("COMMAND (UART2): " + cmd_str);
            serialCli.parse(cmd_str);
            USBserial.flush();
            Serial2.print("# ");
            USBserial.setSerialOutput(prevOut);
            if (!cmd_str.startsWith("nav") && !cmd_str.startsWith("option")) { backToMenu(); }
        }
        return;
    }
#endif
    if (!serialDevice->available()) return;

    String cmd_str = serialDevice->readStringUntil('\n');
    Serial.println("COMMAND: " + cmd_str);
    serialCli.parse(cmd_str);
    serialDevice->print("# "); // prompt

    // forced menu redrawn if the command is not "nav" or "option"
    // it allows navigation commands to be executed without returning to the menu, while other commands will
    // return to the menu after execution.
    String cmd_trimmed = cmd_str;
    cmd_trimmed.trim();
    if (!cmd_trimmed.startsWith("nav") && !cmd_trimmed.startsWith("option")) { backToMenu(); }
}

void _serialCmdsTaskLoop(void *pvParameters) {
    Serial.begin(115200);
#ifdef ENABLE_UART2_CLI
    Serial2.begin(115200, SERIAL_8N1, 16, 17);
#endif
    while (1) {
        handleSerialCommands(serialCli);
        // handleSerialCommands() runs one command per pass, so a burst queued by
        // the BLE app used to pay the full idle tick between each one. Still always
        // yields, just sooner when there is more input waiting.
#ifdef ENABLE_UART2_CLI
        bool hasInput = serialDevice->available() || Serial2.available();
#else
        bool hasInput = serialDevice->available();
#endif
        vTaskDelay(pdMS_TO_TICKS(hasInput ? 1 : 10));
    }
}

void startSerialCommandsHandlerTask(bool initQueues) {
    if (initQueues) {
        cmdQueue = xQueueCreate(2, sizeof(CmdPacket));
        rspQueue = xQueueCreate(2, sizeof(bool));
    }

    xTaskCreatePinnedToCore(
        _serialCmdsTaskLoop,         // Function to implement the task
        "serialcmds",                // Name of the task (any string)
        SERIAL_CMDS_TASK_STACK_SIZE, // Stack size in bytes
        NULL, // This is a pointer to the parameter that will be passed to the new task. We are not using it
              // here and therefore it is set to NULL.
        2,    // Priority of the task
        &serialcmdsTaskHandle, // Task handle (optional, can be NULL).
#if SOC_CPU_CORES_NUM > 1
        1 // Core where the task should run. By default, all your Arduino code runs on Core 1 and the Wi-Fi
          // and RF functions
#else
        0 // Core where the task should run. ESP32-C5 has only one core
#endif
    ); // (these are usually hidden from the Arduino environment) use the Core 0.
    if (!serialcmdsTaskHandle) { Serial.println("Failed to create Serial Commands Handler task"); }
}
