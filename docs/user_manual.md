# QuakeLocate - User Manual

## Initial Setup

1. Place the access point and floor node in stable positions.
2. Check all electrical connections.
3. Connect the LoRa antennas before powering the devices.
4. Power the access point, node and pager.
5. Verify that the pager LCD operates correctly.

## Communication Test

1. Send a test message from the access point.
2. Check the received message on the pager.
3. Repeat the test using the floor node.
4. Inspect Arduino Serial Monitor for communication logs.

## Dashboard

1. Start the local Mosquitto MQTT broker.
2. Open the QuakeLocate dashboard in a web browser.
3. Select Live MQTT mode.
4. Verify the MQTT connection status.
5. Monitor device statuses and communication events.

Simulation mode can be used to demonstrate the proposed system
without physical hardware integration.

## Troubleshooting

- Check the power supply if a device does not start.
- Check LoRa frequency and radio settings if messages are missing.
- Check antenna connections and device distance.
- Check LCD wiring and contrast if the display is unreadable.
- Check MQTT and WebSocket settings if the dashboard is disconnected.

## Safety

QuakeLocate is an educational prototype and must not be used as
a substitute for certified emergency communication equipment.
