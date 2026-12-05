#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>

// Fixed-channel SoftAP configuration (Channel 6)
static const char *AP_SSID = "ESP-Bridge";
static const char *AP_PASS = "12345678";
static const int AP_CHANNEL = 6;

// UART2 pins wired to ESP A (cross-connected: ESP B TX 17 -> ESP A RX 16, ESP B RX 16 <- ESP A TX 17)
static const int UART2_RX_PIN = 16;
static const int UART2_TX_PIN = 17;
static const unsigned long UART2_BAUD = 115200;

WebServer server(80);

// Ring buffer for UART responses
static const size_t LOG_BUF_SIZE = 8192;
static String logBuffer;

static void appendLog(const String &text) {
    logBuffer += text;
    if (logBuffer.length() > LOG_BUF_SIZE) {
        logBuffer.remove(0, logBuffer.length() - LOG_BUF_SIZE);
    }
}

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>ESP-B UART Bridge</title>
  <style>
    :root {
      --bg: #0f1115;
      --card: #171a21;
      --border: #2a303c;
      --text: #e6edf3;
      --muted: #8b949e;
      --accent: #3fb950;
      --accent-dim: #1f3b26;
      --btn: #21262d;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      padding: 14px;
      background: var(--bg);
      color: var(--text);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, monospace;
    }
    .wrap { max-width: 680px; margin: 0 auto; display: flex; flex-direction: column; gap: 12px; }
    .hdr {
      display: flex; justify-content: space-between; align-items: center;
      background: var(--card); border: 1px solid var(--border); border-radius: 8px; padding: 10px 14px;
    }
    .hdr h1 { margin: 0; font-size: 16px; }
    .badge { font-size: 12px; color: var(--accent); background: var(--accent-dim); padding: 3px 8px; border-radius: 999px; }
    .card {
      background: var(--card); border: 1px solid var(--border); border-radius: 8px; padding: 12px;
      display: flex; flex-direction: column; gap: 10px;
    }
    .grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(96px, 1fr)); gap: 8px; }
    button {
      background: var(--btn); color: var(--text); border: 1px solid var(--border);
      border-radius: 6px; padding: 10px 8px; font-size: 13px; cursor: pointer;
    }
    button:active { opacity: 0.75; }
    button.primary { background: var(--accent-dim); border-color: var(--accent); color: var(--accent); font-weight: 600; }
    form { display: flex; gap: 8px; }
    input[type="text"] {
      flex: 1; background: var(--bg); color: var(--text); border: 1px solid var(--border);
      border-radius: 6px; padding: 10px; font-size: 14px; font-family: monospace;
    }
    pre {
      margin: 0; background: #090b0e; border: 1px solid var(--border); border-radius: 6px;
      padding: 10px; height: 300px; overflow-y: auto; white-space: pre-wrap; word-break: break-word;
      font-size: 12px; line-height: 1.4; color: #c9d1d9;
    }
    .row { display: flex; justify-content: space-between; align-items: center; font-size: 12px; color: var(--muted); }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="hdr">
      <h1>ESP-B UART Bridge</h1>
      <span class="badge">AP Ch 6 &bull; 115200</span>
    </div>

    <div class="card">
      <div class="grid">
        <button onclick="sendCmd('info')">info</button>
        <button onclick="sendCmd('free')">free</button>
        <button onclick="sendCmd('help')">help</button>
        <button onclick="sendCmd('uptime')">uptime</button>
        <button onclick="sendCmd('nav up')">nav up</button>
        <button onclick="sendCmd('nav down')">nav down</button>
        <button onclick="sendCmd('nav sel')">nav sel</button>
        <button onclick="sendCmd('nav esc')">nav esc</button>
      </div>
      <form onsubmit="event.preventDefault(); sendInput();">
        <input id="cmdInput" type="text" placeholder="Enter Bruce CLI command..." autocomplete="off" />
        <button class="primary" type="submit">Send</button>
      </form>
    </div>

    <div class="card">
      <div class="row">
        <span>UART2 Output (ESP A)</span>
        <button style="padding:4px 10px;font-size:12px;" onclick="clearLogs()">Clear</button>
      </div>
      <pre id="logBox">Waiting for UART2 output...</pre>
    </div>
  </div>

  <script>
    const logBox = document.getElementById('logBox');
    const cmdInput = document.getElementById('cmdInput');
    let lastLen = -1;

    async function sendCmd(cmd) {
      if (!cmd) return;
      try {
        await fetch('/cmd', {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: 'cmd=' + encodeURIComponent(cmd)
        });
        setTimeout(pollLogs, 80);
      } catch (e) {
        console.error(e);
      }
    }

    function sendInput() {
      const cmd = cmdInput.value.trim();
      if (!cmd) return;
      cmdInput.value = '';
      sendCmd(cmd);
    }

    async function clearLogs() {
      await fetch('/clear', { method: 'POST' });
      lastLen = -1;
      logBox.textContent = '';
    }

    async function pollLogs() {
      try {
        const res = await fetch('/logs');
        const txt = await res.text();
        if (txt.length !== lastLen) {
          lastLen = txt.length;
          logBox.textContent = txt || '(empty)';
          logBox.scrollTop = logBox.scrollHeight;
        }
      } catch (e) {}
    }

    setInterval(pollLogs, 400);
    pollLogs();
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
    server.send_P(200, "text/html", INDEX_HTML);
}

void handleCmd() {
    if (!server.hasArg("cmd")) {
        server.send(400, "text/plain", "Missing cmd");
        return;
    }
    String cmd = server.arg("cmd");
    cmd.trim();
    if (cmd.length() > 0) {
        Serial2.print(cmd);
        Serial2.print('\n');
        Serial.println("[TX->A] " + cmd);
        appendLog("\n> " + cmd + "\n");
    }
    server.send(200, "text/plain", "OK");
}

void handleLogs() {
    server.send(200, "text/plain", logBuffer);
}

void handleClear() {
    logBuffer = "";
    server.send(200, "text/plain", "Cleared");
}

void setup() {
    Serial.begin(115200);
    Serial2.begin(UART2_BAUD, SERIAL_8N1, UART2_RX_PIN, UART2_TX_PIN);

    WiFi.mode(WIFI_AP);
    IPAddress apIP(192, 168, 4, 1);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
    WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, 0, 4);

    server.on("/", HTTP_GET, handleRoot);
    server.on("/cmd", HTTP_POST, handleCmd);
    server.on("/logs", HTTP_GET, handleLogs);
    server.on("/clear", HTTP_POST, handleClear);
    server.begin();

    Serial.println();
    Serial.println("ESP-B UART Bridge Ready");
    Serial.print("AP SSID: ");
    Serial.print(AP_SSID);
    Serial.print(" | Channel: ");
    Serial.println(AP_CHANNEL);
    Serial.print("WebUI URL: http://");
    Serial.println(WiFi.softAPIP());
}

void loop() {
    server.handleClient();

    while (Serial2.available()) {
        char c = static_cast<char>(Serial2.read());
        Serial.write(c);
        appendLog(String(c));
    }

    // Also allow typing directly in ESP B's USB Serial Monitor to forward to ESP A
    while (Serial.available()) {
        char c = static_cast<char>(Serial.read());
        Serial2.write(c);
    }
}
