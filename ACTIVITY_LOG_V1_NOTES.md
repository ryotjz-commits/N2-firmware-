# N2 Activity Log & Monitoring Navigation V1

## Scope
This revision adds a dedicated Monitor page that groups the existing Device Health Center with a new Activity Log. Existing Home, Timer, Schedule, Wi-Fi, and System page IDs and API routes are retained.

## Activity Log
- Stores the newest 24 events in a separate Preferences namespace: `n2events`.
- Does not reuse or rename existing configuration keys in the `n2iot` namespace.
- Survives ESP32 restart and power loss.
- Events include relay transitions and source, timer start/cancel/finish/recovery, schedule configuration, Wi-Fi/Blynk connectivity transitions, time becoming valid, boot, restart, and reset requests.
- Timestamps use ESP32 epoch when valid; otherwise the UI displays uptime.
- `GET /api/events` reads history.
- `POST /api/events/clear` clears only event history and writes a new clear-history event. It does not erase Wi-Fi, Blynk, relay, timer, or schedule configuration.

## Navigation
- Added `Monitor` as the sixth bottom tab.
- Moved Device Health Center from System to Monitor.
- Added Activity Log below Device Health Center.
- Existing configuration and automation pages remain separate and keep their existing IDs.

## Validation status
- Dashboard JavaScript passed `node --check`.
- Static HTML checks: all six page sections close correctly, div counts balance, six navigation buttons are present, and event API routes are registered.
- Arduino ESP32 compilation was not run in this environment. Run the repository GitHub Actions workflow before flashing hardware.

## Safe test plan
1. Build with GitHub Actions; do not flash if compilation fails.
2. Open Dashboard > Monitor and verify Device Health loads.
3. Toggle a relay from the dashboard, physical button, and Blynk; confirm source labels.
4. Start, cancel, and complete a timer; verify corresponding entries.
5. Change a schedule and verify its configuration entry.
6. Disconnect/reconnect Wi-Fi and Blynk; verify transition entries.
7. Restart ESP32; verify previous events remain and a boot entry is added.
8. Clear Activity Log; confirm only history is cleared and all device configuration remains intact.
