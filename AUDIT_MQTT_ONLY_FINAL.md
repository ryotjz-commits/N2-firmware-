# N2 IOT — MQTT-only cleanup report

Date: 25 December 2026

## Applied changes

- Removed Blynk manager source/header, sketch include, build dependency, relay source enum, activity-log polling, dashboard UI, dashboard JavaScript functions, and `/api/blynk*` routes.
- Removed Virtual Pin mapping from dashboard state and backup output. Restore still accepts legacy schema V1 files with extra Blynk fields but ignores those fields.
- Removed old Blynk token/validation and Virtual Pin NVS keys during storage initialization; existing Wi-Fi, relay, timer, schedule, channel-name, and MQTT settings are retained.
- MQTT is the only cloud transport. Local AP dashboard and physical controls remain local and independent.
- MQTT automation retained state includes `timerTarget`; timer and schedule changes publish updated automation state immediately.
- MQTT connection-loss transitions are recorded in Activity Log. Socket timeout was reduced from 5 to 3 seconds to bound blocking during broker operations.
- Dashboard health summary now reports MQTT connection state.
- Documentation and GitHub Actions dependencies were updated for MQTT-only firmware.

## Static checks performed

- Confirmed no Blynk manager/API/UI/source references remain in active firmware code. Only legacy NVS key removal and migration documentation mention the retired integration.
- Extracted dashboard inline JavaScript and passed `node --check`.
- Checked dashboard direct DOM references: all referenced IDs exist in the page HTML.
- Reviewed MQTT topic handlers, payload validation, retained state publishing, ACK, reconnect backoff, and offline-local behavior at source level.

## Not yet verified

- Arduino ESP32 compilation was not run because `arduino-cli`/PlatformIO is unavailable in this environment.
- No physical ESP32, EMQX, Android APK, or electrical load test was performed.
- Android applications still using Blynk Cloud API must be migrated to the MQTT topic contract in `README.md`; this firmware change does not modify the APK.

Run GitHub Actions and complete hardware/MQTTX tests before flashing a live relay controller.
