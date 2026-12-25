# Compatibility Note — MQTT-only firmware

This firmware no longer supports Blynk Cloud API or Virtual Pin datastreams. Any Android application that still uses Blynk must be migrated to the MQTT topic and payload contract in `README.md` before it can control this firmware remotely.

The firmware-side MQTT command interface supports relay, timer, and schedule commands. State topics include relay state, automation state, device availability, and command acknowledgements. Local dashboard/AP and physical controls remain independent of cloud connectivity.
