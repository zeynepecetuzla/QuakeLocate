# QuakeLocate - Test Plan

| Test ID | Requirement | Test | Acceptance Criteria |
|---|---|---|---|
| T1 | R1 | Earthquake detection | At least 19/20 detections |
| T2 | R2 | False alert rejection | At least 18/20 disturbances rejected |
| T3 | R3 | Alert delivery | Within 10 seconds in 27/30 trials |
| T4 | R4 | Status reporting | Dashboard within 15 s; local cue within 1 s |
| T5 | R5 | Configured location | Correct location in 30/30 trials |
| T6 | R6 | Status visualization | 15/15 correct cases |
| T7 | R7 | Offline communication | Operation without public internet |
| T8 | R8 | Battery endurance | At least 8 hours |
| T9 | R9 | Radio compliance | Verify applicable frequency, power and duty-cycle limits |
| T10 | R10 | ACK and link loss | 1 s timeout; maximum 3 retries; loss indication within 90 s |
| T11 | R11 | Multimodal notification | At least two alert channels |
| T12 | R12 | One-handed operation | At least 9/10 successful activations |
| T13 | R13 | Status terminology | Clear text and symbols without safety claims |
| T14 | R14 | Pager update | Floor and status displayed within 15 s in 10 trials |

## Additional Functional Tests

- Node-to-Pager communication
- Access Point-to-Pager communication
- Manual earthquake detection
- MQTT message reception
- Dashboard functional checks

## Planned Extension

Integrate the HC-SR04 ultrasonic distance sensor into the floor
node and evaluate possible node displacement relative to a fixed
reference surface.

The displacement threshold and acceptance criteria will be
defined after calibration.

## Recorded Measurements

For each communication trial, record:

- Sender and receiver
- Transmitted message
- Received message
- Distance
- Obstacles
- Transmission and reception timestamps
- Success or failure
