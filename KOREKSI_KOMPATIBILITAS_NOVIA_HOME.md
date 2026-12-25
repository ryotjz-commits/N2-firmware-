# NOVIA HOME firmware compatibility

The active cloud protocol is MQTT over TLS/EMQX only. See `README.md` for exact topics and JSON payloads.

The MQTT automation state includes `timerTarget` for each channel so an application can reconstruct the active timer target after reconnect. The Android application must subscribe to retained state topics and correlate command acknowledgements using `requestId`.

Blynk Cloud API and Virtual Pin compatibility have been retired in this firmware revision.
