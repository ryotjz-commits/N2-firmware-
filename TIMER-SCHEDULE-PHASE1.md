# N2 IOT Timer & Schedule – Phase 1

## Change in this phase
- Added MQTT timer actions `pause` and `resume` alongside existing `start` and `cancel`.
- Pause computes and persists the remaining duration before freezing the timer.
- Resume restarts the monotonic countdown using the persisted remaining duration.
- Existing timer start/cancel and schedule formats are retained.

## MQTT command examples
Topic: `novia/{deviceId}/cmd/timer`

Pause:
```json
{"requestId":"t-pause-01","channel":1,"action":"pause"}
```

Resume:
```json
{"requestId":"t-resume-01","channel":1,"action":"resume"}
```

Existing start:
```json
{"requestId":"t-start-01","channel":1,"action":"start","target":false,"durationMs":60000}
```

Existing cancel:
```json
{"requestId":"t-cancel-01","channel":1,"action":"cancel"}
```

ACK continues to be published on the existing ACK topic. State continues to be published on `novia/{deviceId}/state/automation` and includes `timerPaused` and `remainingMs`.

## Scope and limitations
- The current firmware timer storage and state model is still one timer per physical relay channel (four channels). This phase does not yet implement arbitrary dashboard-component targets or multiple independent timers.
- A paused timer remains paused in RAM. After a power restart, existing boot-recovery behavior holds persisted active timers until NTP becomes valid, then resumes the saved remaining duration. The explicit pause state itself is not persisted as a separate durable state.
- Weekly/day-specific and one-shot calendar schedules are not implemented in this phase.
- Source-level review and ZIP integrity checks are not equivalent to an ESP32 compile or hardware test. Compile and test on the target board before deployment.
