# N2 Offline Time Management — Fail Safe

## Changes
- Added `src/time_manager.h/.cpp` as the central NTP time-validity manager.
- NTP configuration is triggered when Wi-Fi becomes connected.
- Time states exposed by `/api/state`: `TIME_INVALID`, `SYNCED`, `OFFLINE_HOLDOVER`.
- Dashboard clock now displays ESP32 time and its validity state instead of the phone/browser clock.
- Daily schedule uses the Time Manager and does not execute until valid NTP time has been observed after the current boot.
- Timer records restored from NVS are paused until NTP time becomes valid. Their remaining time is resumed from the last saved checkpoint; outage duration is not deducted.
- A newly started timer still uses `millis()` and can run offline without waiting for NTP.
- Relay state restoration and central `relay.setRelay()` control path are unchanged.

## Important limitation
Without an RTC or another persistent time source, ESP32 cannot determine how long it was without power. A restored timer therefore resumes from its last NVS checkpoint after NTP becomes valid; it cannot account for powered-off time.

## Compatibility
The existing timer duration contract remains 1–10080 minutes (up to 7 days) in this firmware revision. This was retained to avoid silently breaking existing dashboard/Blynk clients.

## Validation
The dashboard JavaScript passed `node --check` and source-level consistency checks passed. This package has not been compiled with the ESP32 Arduino toolchain in this environment; run the included GitHub Actions workflow or compile with Arduino CLI before flashing.
