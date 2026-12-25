# N2 Offline Time Management — Fail Safe

- NTP configuration is triggered when Wi-Fi becomes connected.
- Time states are exposed by `/api/state`: `TIME_INVALID`, `SYNCED`, and `OFFLINE_HOLDOVER`.
- Daily schedules do not execute until valid NTP time has been observed after the current boot.
- Timer records restored from NVS are paused until NTP time becomes valid. Remaining time resumes from the last saved checkpoint; outage duration is not deducted.
- A newly started timer uses `millis()` and can run offline without waiting for NTP.
- Relay state restoration and central `relay.setRelay()` control path remain local and independent of MQTT.
- Timer duration contract: 1–10080 minutes in the local dashboard API. MQTT timer commands use `durationMs` (milliseconds); the app must convert minutes × 60000.

## Important limitation

Without an RTC or another persistent time source, ESP32 cannot determine how long it was without power. A restored timer therefore resumes from its last NVS checkpoint after NTP becomes valid; it cannot account for powered-off time.

## Validation

Run the GitHub Actions ESP32 build and test AP-only operation, timer recovery, and daily schedules on hardware.
