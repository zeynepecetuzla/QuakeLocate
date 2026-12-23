# QuakeLocate Dashboard

## Overview

The QuakeLocate dashboard is a web-based monitoring interface
developed using HTML, CSS and JavaScript for the interdisciplinary
design project.

## Features

- Three-floor building visualization
- Earthquake alert monitoring
- Coordinator and remote node status tracking
- Portable pager status monitoring
- Real-time MQTT message processing
- Seismic telemetry charts
- Current and peak acceleration display
- Timestamped event logs
- Simulation and Live MQTT modes

## Technologies

- HTML, CSS and JavaScript
- MQTT and JSON
- Eclipse Mosquitto
- WebSocket
- Ubuntu (WSL)

## How to Run

1. Install Mosquitto and Mosquitto clients.
2. Configure the local MQTT broker.
3. Enable MQTT port 1883 and WebSocket port 9001.
4. Start the MQTT broker.
5. Open the Dashboard V7 HTML file in a web browser.
6. Select Live MQTT mode.
7. Connect to ws://127.0.0.1:9001.

The dashboard subscribes to quakelocate/#.

An example local broker configuration is provided in
mosquitto.conf for development and demonstration purposes.

## MQTT Testing

After connecting the dashboard to the broker, run the
following command from the dashboard directory:

    bash mqtt_test.sh

The test script publishes 19 simulated MQTT messages:
- 5 alert and device status messages
- 14 seismic telemetry messages

## Software Test Results

- Received MQTT messages: 19
- Functional checks: 12/12 passed
- Peak simulated acceleration: 0.52 g
- Final simulated acceleration: 0.01 g

Test screenshots are available in the screenshots directory.

The original MQTT commands were tested successfully.
The combined test script and example broker configuration
have not yet been independently retested together.

## Prototype Limitations

All MQTT test values are simulated sample data.
They do not represent real earthquake measurements or
verified occupant locations.

Local MQTT communication and dashboard functionality
have been demonstrated. Full physical hardware integration
remains to be verified.

Device acknowledgement does not establish occupant safety.

Authentication and encryption are required before
deployment outside a controlled local test environment.

## V8 – Live Hardware Integration

Dashboard V8 supports real sensor telemetry from the ESP32 Access Point through a Python Serial–MQTT bridge.

### Setup

1. Connect the ESP32 Access Point via USB.
2. Install the required Python libraries:

   `python -m pip install pyserial paho-mqtt`

3. Start the Mosquitto MQTT broker.
4. Close Arduino Serial Monitor.
5. Run `python serial_mqtt_bridge.py`.
6. Open `QuakeLocate_Dashboard_v8_updated.html`.
7. Select Live MQTT and connect to `ws://127.0.0.1:9001`.

The default serial configuration is COM5 at 115200 baud. The COM port may need to be adjusted on other computers.

### Verified Features

- Real ESP32 sensor telemetry
- Serial-to-MQTT data transmission
- Live seismic visualization
- AP alarm and reported alarm peak
- Telemetry freshness monitoring
- Node acknowledgment timeout indication

### Current Limitations

- The original AP firmware is retained.
- Telemetry temporarily pauses while the AP waits for a node acknowledgment.
- Sensor calibration and false-alarm rejection require further validation.
- Physical Node and Pager integration tests are pending.
- Automatic failover and alternative communication routes have not been verified.
- The prototype is not a certified earthquake detection or life-safety system.

Dashboard V7 is retained as the previous version. Dashboard V8 supports both simulation and live hardware input.

## Developer

Zeynep Ece Tuzla
Software Engineering
Dashboard Development and MQTT Software Testing
