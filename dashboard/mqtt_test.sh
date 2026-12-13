#!/bin/bash

# QuakeLocate Dashboard - MQTT Sample Data Test
# All published values are simulated.
# These messages do not represent real sensor readings
# or verified occupant locations.
# Start the dashboard in Live MQTT mode before running.

# Earthquake alert
mosquitto_pub -h localhost -t "quakelocate/alert" -m '{"status":"detected","source":"simulation"}'

# Coordinator - Node 03
mosquitto_pub -h localhost -t "quakelocate/node/03" -m '{"status":"online","source":"simulation"}'

# Floor 1 - Node 01
mosquitto_pub -h localhost -t "quakelocate/node/01" -m '{"status":"acknowledged","source":"simulation"}'

# Floor 2 - Node 02
mosquitto_pub -h localhost -t "quakelocate/node/02" -m '{"status":"no_response","source":"simulation"}'

# Portable pager
mosquitto_pub -h localhost -t "quakelocate/pager/01" -m '{"status":"acknowledged","source":"simulation"}'

# Simulated seismic telemetry
for v in 0.02 0.04 0.08 0.21 0.38 0.52 0.31 0.45 0.19 0.28 0.12 0.06 0.03 0.01; do
    mosquitto_pub -h localhost -t "quakelocate/seismic" -m "{\"acceleration\":$v,\"source\":\"simulation\"}"
    sleep 0.5
done
