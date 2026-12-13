# QuakeLocate - Test Results

## Hardware Functional Tests

| Test | Observed Result | Status |
|---|---|---|
| Node-to-Pager communication | Successful communication reported by the team | Functional PASS |
| Access Point-to-Pager communication | Successful communication reported by the team | Functional PASS |
| LCD1602 display | Display operated successfully during subsystem testing | Functional PASS |
| Vibration motor | Motor switching tested separately | Functional PASS |
| MPU-6050 earthquake detection | Manual shaking triggered an alert | Functional PASS |
| Alert retransmission | 10 transmissions at approximately 2-second intervals | Partial |
| Automatic failover | Not verified | Pending |
| Battery endurance | Not measured | Pending |
| HC-SR04 displacement detection | Not integrated | Pending |
| Communication latency | Not measured | Pending |
| Packet delivery ratio | Not measured | Pending |

## Earthquake Detection Results

- Sampling rate: 100 Hz
- STA/LTA trigger threshold: 4
- Observed peak STA/LTA ratio: 21.67
- Alert trigger time during manual shaking: approximately 1 second
- Retransmission intervals: 2.03-2.09 seconds

Formal earthquake detection accuracy tests remain pending.

## MQTT and Dashboard Tests

Test date: 12 December 2026

| Metric | Result |
|---|---|
| Published sample messages | 19 |
| Received sample messages | 19 |
| Alert and status messages | 5 |
| Seismic telemetry messages | 14 |
| Functional checks | 12 |
| Passed checks | 12 |
| Failed checks | 0 |
| Final simulated acceleration | 0.01 g |
| Peak simulated acceleration | 0.52 g |

## Limitations

MQTT testing used simulated JSON data independently of the
physical ESP32-LoRa devices.

Hardware communication trial counts, latency, range and packet
delivery ratios have not been recorded.

QuakeLocate is an educational proof of concept, not a certified
emergency communication system.
