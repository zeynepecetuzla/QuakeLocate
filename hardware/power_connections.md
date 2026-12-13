# QuakeLocate - Power Connections

The system uses ESP32-based devices with LoRa communication modules.

## Power Requirements

- ESP32 GPIO logic: 3.3 V
- Ra-02 radio supply: 3.3 V
- All interconnected modules must share a common ground.
- Battery charging requires a compatible charging and protection circuit.
- Motor switching requires a suitable transistor driver and protection diode.

## Battery Operation

The original battery endurance target is at least 8 hours.

Actual current consumption and battery endurance have not yet
been measured under controlled conditions.

## Planned HC-SR04 Sensor

The standard HC-SR04 module uses a 5 V supply. Its ECHO signal
requires a suitable voltage-level interface before connection
to the ESP32.

The final power wiring must be verified against the assembled
hardware before continuous battery operation.
