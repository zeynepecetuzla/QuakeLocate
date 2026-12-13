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

## Developer

Zeynep Ece Tuzla
Software Engineering
Dashboard Development and MQTT Software Testing
