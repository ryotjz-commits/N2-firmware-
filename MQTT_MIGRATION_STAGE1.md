# N2 IOT MQTT Migration — Stage 1 Firmware Core

## Scope
- MQTT is the cloud control path. Firmware no longer starts or services the Blynk manager.
- AP dashboard remains active and continues to control relays directly through local HTTP.
- Relay polarity, pins, stored state, buttons, timers, schedules, NTP, activity log, MQTT TLS and existing MQTT topics are retained.
- Legacy Blynk source and backup fields are retained for source/data compatibility, but are not started by `setup()`/`loop()` and relay changes no longer call Blynk.

## MQTT topics
Base: `novia/<deviceId>/`

| Topic | Direction | Purpose | Retain |
|---|---|---|---|
| `cmd/relay` | APK -> ESP32 | Relay command | No |
| `cmd/timer` | APK -> ESP32 | Start/cancel timer | No |
| `cmd/schedule` | APK -> ESP32 | Save daily schedule | No |
| `state/relay` | ESP32 -> APK | Actual relay state | Yes |
| `state/status` | ESP32 -> APK | Online/LWT/IP | Yes |
| `state/automation` | ESP32 -> APK | Timer and schedule state | Yes |
| `state/ack` | ESP32 -> APK | Request result | No |

### Relay command (new canonical format)
```json
{"requestId":"req-001","channel":1,"state":1}
```
Compatibility payload remains supported:
```json
{"ch1":1,"ch2":0,"ch3":1,"ch4":0,"device":"esp1"}
```

### Timer command
Start:
```json
{"requestId":"req-002","channel":1,"action":"start","target":false,"durationMs":60000}
```
Cancel:
```json
{"requestId":"req-003","channel":1,"action":"cancel"}
```

### Schedule command
```json
{"requestId":"req-004","channel":1,"enabled":true,"onMinute":420,"offMinute":1320}
```
`channel` is 1..4; minutes are 0..1439 from midnight. If ON and OFF are equal, existing scheduler semantics are retained (no active window).

### ACK
```json
{"requestId":"req-001","ok":true,"message":"relay_diterapkan","device":"esp1"}
```

## Important delivery semantics
Current firmware uses PubSubClient. This stage subscribes commands at QoS 0 and publishes with PubSubClient's supported QoS 0 API. `requestId` enables app-side correlation but does not itself provide broker QoS 1 delivery. Do not claim exactly-once delivery. App must use desired-state commands (ON/OFF, not toggle), deduplicate request IDs, and reconcile against retained `state/relay`.

## Build status
Source package updated. It has not been compiled with ArduinoDroid / ESP32 core in this environment. Compile and hardware tests are required before flashing a live controller.
