# Activity Log V1

- Activity Log stores a bounded history of 24 events in NVS.
- Events include relay transitions and source (button, dashboard, MQTT, timer, schedule), timer start/cancel/finish/recovery, schedule configuration, Wi-Fi transitions, time validity, boot, restart, and reset requests.
- `GET /api/events` reads history.
- `POST /api/events/clear` clears only event history and writes a new clear-history event. It does not erase Wi-Fi, MQTT, relay, timer, or schedule configuration.
- The dashboard displays the latest events and supports manual refresh and clear.

## Hardware test

1. Toggle relay from dashboard and physical button; confirm source labels.
2. Toggle relay through MQTT; confirm source label and retained state.
3. Start/cancel/finish a timer and confirm events.
4. Change schedule and confirm event.
5. Disconnect/reconnect Wi-Fi and MQTT; verify local control remains available.
6. Clear history and confirm configuration is unchanged.
