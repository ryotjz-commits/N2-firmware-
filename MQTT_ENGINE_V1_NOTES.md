# NOVIA HOME MQTT Engine V1

## Status
MQTT Engine V1 is an incremental firmware addition. Existing relay, local dashboard, timer/schedule, Wi-Fi, Activity Log, and Blynk modules are retained.

## Broker defaults
- Host: `zfff819f.aka.ap-southeast-1.emqxsl.com`
- Port: `8883`
- Transport: MQTT over TLS (`WiFiClientSecure`)
- Device ID examples: `esp1`, `esp2`, `esp3`, `esp4`
- Client ID is generated uniquely from device ID and ESP32 eFuse MAC.

## Required configuration
The supplied DigiCert Global Root G2 PEM is bundled in src/emqx_ca.h for TLS server verification. MQTT usernames/passwords remain per-device configuration and are not embedded in source.

Local dashboard API:
- `GET /api/mqtt/status`
- `POST /api/mqtt/config` (`application/x-www-form-urlencoded`)

POST fields:
- `deviceId`: `esp1` / `esp2` / `esp3` / `esp4`
- `username`: individual EMQX username, e.g. `novia_esp1`
- `password`: password for that individual user
- `host`: `zfff819f.aka.ap-southeast-1.emqxsl.com`
- `port`: `8883`
- `caCertificate`: optional; if omitted, firmware uses the bundled EMQX CA certificate. If supplied, it must be a complete PEM certificate

Example curl (replace placeholders; do not commit credentials):

```bash
curl -X POST http://192.168.4.1/api/mqtt/config \
  --data-urlencode 'deviceId=esp1' \
  --data-urlencode 'username=novia_esp1' \
  --data-urlencode 'password=YOUR_DEVICE_PASSWORD' \
  --data-urlencode 'host=zfff819f.aka.ap-southeast-1.emqxsl.com' \
  --data-urlencode 'port=8883' \
  --data-urlencode 'caCertificate@emqx-ca.pem'
```

## Topics
For `esp1` (same pattern for other device IDs):
- Subscribe: `novia/esp1/cmd/#`
- Relay command: `novia/esp1/cmd/relay`
- Relay state: `novia/esp1/state/relay`
- Availability: `novia/esp1/state/status`

Relay command payload accepts integer or boolean values:

```json
{"ch1":1,"ch2":0,"ch3":0,"ch4":1}
```

Relay state payload reports actual output state and includes `device` and `uptime` fields. Commands are not retained. Availability is retained and Last Will publishes `online:false` after an ungraceful disconnect.

## Offline policy
If Wi-Fi/Internet is unavailable, the MQTT client disconnects and the local ESP32 functions continue operating. Existing local relay, buttons, timer, schedule and dashboard logic is not gated by MQTT. Reconnection uses bounded backoff.

## Important V1 limitations / deployment checklist
1. PubSubClient publishes at QoS 0 (its publish API does not provide QoS 1). Subscribe is QoS 0. Do not assume QoS 1 delivery guarantees in this V1.
2. CA PEM is mandatory. TLS verification is enabled; there is no `setInsecure()` fallback.
3. ESP32 Preferences/NVS stores MQTT credentials. This firmware does not enable ESP-IDF NVS flash encryption; protect physical access and use unique device passwords.
4. The local dashboard API currently exposes MQTT configuration endpoints but the visual settings form and dashboard authentication are not yet added. Do not expose the local dashboard to an untrusted network.
5. The Android APK MQTT engine is not part of this firmware patch. APK integration follows after ESP1 passes the MQTTX round-trip test.
6. MQTT broker hostname is stored in a persistent global String because PubSubClient retains the pointer passed to setServer(). Compile and hardware-test this revision before flashing. Test ESP1 first, then provision ESP2–ESP4 with their own IDs and credentials.
