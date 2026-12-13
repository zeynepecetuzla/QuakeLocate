# QuakeLocate - System Architecture

QuakeLocate is an infrastructure-independent earthquake
communication and monitoring prototype.

## Hardware Subsystems

### Access Point

- ESP32 microcontroller
- LoRa Ra-02 communication module
- MPU-6050 accelerometer
- Central earthquake detection
- Alert transmission

### Floor Node

- ESP32 microcontroller
- LoRa Ra-02 communication module
- Configured floor and location information
- Planned message relay functionality
- Planned HC-SR04 displacement detection

### Pager

- ESP32 microcontroller
- LoRa Ra-02 communication module
- LCD1602 display
- Vibration motor
- LED indicators and control buttons

## Software Subsystems

- HTML, CSS and JavaScript monitoring dashboard
- Local Mosquitto MQTT broker
- WebSocket communication
- JSON-based messages
- Seismic telemetry visualization

## Demonstrated Hardware Links

Node <--> Pager

Access Point <--> Pager

## Proposed Integrated Architecture

Access Point <--> Floor Node <--> Pager

Access Point --> MQTT Broker --> Web Dashboard

The complete hardware-to-dashboard integration and automatic
failover functionality remain pending.

## Planned Node Displacement Detection

An HC-SR04 ultrasonic sensor will measure the distance between
the node and a reference surface. Significant distance changes
will indicate that the configured node location may be unreliable.

This feature has not yet been implemented or verified.
