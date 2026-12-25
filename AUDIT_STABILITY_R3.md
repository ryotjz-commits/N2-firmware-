# N2 IOT Stability Audit — historical baseline

The prior r3 audit addressed dashboard heap/string handling and polling frequency. Its old Blynk/Virtual Pin compatibility statements are superseded by the MQTT-only migration documented in `MQTT_MIGRATION_STAGE1.md` and `README.md`.

Current architecture preserves relay pins/polarity, local AP dashboard, physical controls, timer/schedule, NTP, NVS, and Activity Log. Cloud communication is MQTT over TLS only.

A successful GitHub Actions ESP32 compile and physical ESP32 DevKit V1 test are still required before deployment.
