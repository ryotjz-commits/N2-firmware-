# NOVIA HOME MQTT Engine

- Transport: MQTT over TLS using `WiFiClientSecure` and PubSubClient.
- Default broker: `zfff819f.aka.ap-southeast-1.emqxsl.com:8883`.
- Device-specific credentials are stored in NVS and configured through `/api/mqtt/config`.
- Topics and JSON command/state formats are documented in `README.md`.
- Relay state is published retained whenever a relay changes; automation state is published after timer/schedule changes and at the periodic refresh interval.
- Reconnect uses bounded backoff. Wi-Fi or broker outage must not block local relay, timer, schedule, or AP dashboard operation.
- PubSubClient publish is QoS 0; do not assume QoS 1 delivery guarantees.
- TLS certificate validation remains enabled; no insecure TLS fallback is used.
- Dashboard authentication is not implemented. Do not expose the local dashboard to untrusted networks.
