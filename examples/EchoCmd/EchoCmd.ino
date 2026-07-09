// EchoCmd.ino
//
// Minimal BridgeProtocol firmware example. Implements a single "PING"
// command that replies {"ok": true, "msg": "pong"} — pairs with
// examples/echo_cmd.py on the Python (espbridge) side.
//
// Board: ESP32-C3 SuperMini / ESP32-S3 (native USB CDC)
//
// Required build_flags in platformio.ini:
//   -DARDUINO_USB_MODE=1
//   -DARDUINO_USB_CDC_ON_BOOT=1     <- critical, or Serial maps to UART0
//   -DCONFIG_AUTOSTART_ARDUINO=1

#include <BridgeProtocol.h>

BridgeProtocol bridge(Serial);

void onCmd(uint8_t id, JsonDocument& doc) {
  const char* cmd = doc["cmd"] | "";

  if (strcmp(cmd, "PING") == 0) {
    bridge.sendResp(id, true, "pong");
    return;
  }

  bridge.sendResp(id, false, "unknown cmd");
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  bridge.onCmd(onCmd);

  Serial.println("ESP32_READY");
}

void loop() {
  bridge.update();

  // Optional: send a heartbeat event every 5s so the host can confirm
  // the link is alive even with no commands in flight.
  static uint32_t lastBeat = 0;
  if (millis() - lastBeat > 5000) {
    lastBeat = millis();
    JsonDocument doc;
    doc["uptime"] = millis();
    doc["heap"] = ESP.getFreeHeap();
    bridge.sendEvent("heartbeat", doc);
  }
}
