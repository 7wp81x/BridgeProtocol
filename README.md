# BridgeProtocol

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![C++](https://img.shields.io/badge/language-C%2B%2B-blue.svg)
![ESP32](https://img.shields.io/badge/hardware-ESP32-orange.svg)
![Host](https://img.shields.io/badge/host-Termux%20%2F%20Linux-green.svg)

Framed binary USB bridge protocol for ESP32 ↔ Termux/Linux host
communication — no root required on the host side.

This is the firmware-side transport layer extracted from
[NRSuite](https://github.com/7wp81x/NRSuite). It doesn't assume Wi-Fi, IR,
BLE, or any specific use case — it just gets JSON commands and binary
chunks reliably across USB CDC, with request/response matching and
sliding-window-friendly ACKs. Pairs with the
[`espbridge`](https://github.com/7wp81x/ESP-Bridge) Python library, which speaks the exact
same frames.

## Install

**PlatformIO** (`platformio.ini`):
```ini
lib_deps =
    https://github.com/7wp81x/BridgeProtocol.git
    bblanchon/ArduinoJson@^7

build_flags =
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1
    -DCONFIG_AUTOSTART_ARDUINO=1
```

`ARDUINO_USB_CDC_ON_BOOT=1` is critical — without it `Serial` maps to
UART0 (TX/RX pins) instead of native USB, and the host never sees any data.

**Arduino IDE**: copy this whole folder into `~/Documents/Arduino/libraries/BridgeProtocol`.

## Quick start

```cpp
#include <BridgeProtocol.h>

BridgeProtocol bridge(Serial);

void onCmd(uint8_t id, JsonDocument& doc) {
  const char* cmd = doc["cmd"] | "";
  if (strcmp(cmd, "PING") == 0) {
    bridge.sendResp(id, true, "pong");
  }
}

void setup() {
  Serial.begin(115200);
  bridge.onCmd(onCmd);
}

void loop() {
  bridge.update();   // call every loop — processes all available incoming bytes
}
```

See [`examples/EchoCmd`](examples/EchoCmd) for a complete sketch, and the
`espbridge` Python library's `examples/echo_cmd.py` for the matching host
side.

## API

| Method | Purpose |
|---|---|
| `bridge.update()` | Call every `loop()` — parses incoming frames and dispatches callbacks |
| `bridge.onCmd(cb)` | Register handler for incoming `CMD` frames: `void cb(uint8_t id, JsonDocument& doc)` |
| `bridge.onAck(cb)` | Register handler for incoming `ACK` frames: `void cb(uint32_t chunk_index)` |
| `bridge.onHtml(cb)` | Register handler for incoming `HTML`/raw-chunk frames: `void cb(const uint8_t* data, size_t len)` |
| `bridge.sendResp(id, ok, msg)` | Reply to a CMD with `{"ok": ..., "msg": ...}` |
| `bridge.sendEvent(type, doc)` | Send an unsolicited async JSON event (e.g. scan results, heartbeat) |
| `bridge.sendPcapChunk(idx, data, len)` | Send a raw binary chunk (despite the name, use for any binary stream) |
| `bridge.sendRaw(type, id, payload, len)` | Low-level: send any frame type directly |
| `bridge.oversizedFrameCount()` | Diagnostic counter for malformed/oversized frames dropped by the parser |

## Frame format

```
[MAGIC 2B: 0xAD 0xDE][TYPE 1B][ID 1B][LENGTH 4B LE][PAYLOAD NB]
```

| Type  | Hex  | Direction     | Payload |
|-------|------|---------------|---------|
| CMD   | 0x01 | Host → ESP32  | JSON `{"cmd": "...", "args": {...}}` |
| RESP  | 0x02 | ESP32 → Host  | JSON response, matched by frame ID |
| EVENT | 0x03 | ESP32 → Host  | Async JSON, id=0 |
| PCAP  | 0x04 | ESP32 → Host  | Raw binary chunk (id = chunk index) |
| ACK   | 0x05 | Host → ESP32  | JSON `{"chunk": N}` — flow control |
| HTML  | 0x06 | Host → ESP32  | Chunked raw payload upload |

Max payload per frame is `PROTO_MAX_CHUNK` (1024 bytes by default, see
`BridgeProtocol.h`) — chunk larger transfers yourself on top of this.

## License

MIT
