# MQTT-only migration

- MQTT over TLS/EMQX is the sole cloud communication path.
- Blynk manager, Blynk dashboard controls, Blynk API routes, Virtual Pin mapping, and Blynk build dependency have been removed.
- Old Blynk token and Virtual Pin NVS keys are removed during storage initialization (idempotently on boot); relay, Wi-Fi, timer, schedule, and MQTT configuration are preserved.
- Local AP dashboard, physical relay controls, timers, schedules, and Activity Log remain independent of MQTT availability.
- Android clients must use the MQTT topic and JSON contract documented in `README.md`. Previous Blynk Cloud API clients are not compatible with this firmware.
