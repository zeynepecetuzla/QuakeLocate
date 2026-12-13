# QuakeLocate - Pin Connections

## Access Point - ESP32 and LoRa Ra-02

| Ra-02 Pin | ESP32 Pin |
|---|---|
| VCC | 3.3V |
| GND | GND |
| NSS | GPIO5 |
| SCK | GPIO18 |
| MOSI | GPIO23 |
| MISO | GPIO19 |
| RST | GPIO14 |
| DIO0 | GPIO4 |

## Access Point - MPU-6050

| MPU-6050 Pin | ESP32 Pin |
|---|---|
| VCC | 5V, for the breakout module with onboard regulator |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

## Floor Node

See [Node Schematic](schematics/node_schematic.jpg).

## Pager

See [Pager Schematic](schematics/pager_schematic.png).

## Access Point

See [Access Point Schematic](schematics/access_point_schematic.jpeg).

## Planned HC-SR04 Integration

The ultrasonic sensor has not yet been integrated.

GPIO assignments and the required voltage-level interface
will be determined during implementation.

## Floor Node - ESP32 and LoRa Ra-02

| Ra-02 Pin | ESP32 Pin |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SCK | GPIO18 |
| MISO | GPIO19 |
| MOSI | GPIO23 |
| NSS | GPIO5 |
| RST | GPIO14 |
| DIO0 | GPIO27 |

The current node firmware transmits a numbered test message
every 10 seconds. HC-SR04 integration remains future work.
