## Teltonika Test Task

### Overview
This project is an implementation of a test task for Teltonika.
It implements a service that monitors device telemetry messages from an MQTT topic, detects abnormal device states, 
and reports them to a predefined topic.

As additional features, the application supports MQTT QoS 1 and periodically outputs information about all devices from which telemetry has been received. 
Finally, it is capable of tracking stalled devices that have not sent any telemetry for a specific amount of time.

The service architecture is based on three layers:
1. MQTT communication (MQTT Device Client, MQTT Message Codec)
2. Device management (Device Session Dumper, Device Storage, Device Alert Monitor)
3. Utilities (logging, time, etc.)

Based on those modules, the application implements a sample CLI service. In addition to the service itself,
the project contains a demonstration of unit testing with CMocka, a Makefile, and a sample systemd
service file.

### MQTT Specification
Telemetry is published to the `iot/devices/<device_id>/telemetry` topic as JSON messages in the following
format:
```json
{
    "device_id": "string",
    "temperature": "number",
    "humidity": "number",
    "battery": "number",
    "timestamp": "number"
}
```

Alerts are published to the `iot/devices/<device_id>/alert` topic as JSON messages in the following format:
```json
{
    "device_id": "string",
    "alert": "string [ 'LOW_BATTERY' | 'HIGH_TEMPERATURE' | 'HIGH_HUMIDITY' ]",
    "value": "number",
    "timestamp": "number"
}
```

### Dependencies
1. libmosquitto (v2.1.2) for MQTT communication
2. cJSON (v1.7.19) for JSON message serialization/deserialization
3. CMocka (v2.0.4) for unit tests
4. glibc with POSIX/GNU extensions for system calls and CLI argument parsing
5. GCC (v14+) with C23 (`-std=gnu23`) support

### Installation Instructions
The build and installation instructions are provided for Arch Linux.

##### Application Dependencies Installation
```bash
sudo pacman -Syu
sudo pacman -S mosquitto cjson cmocka
sudo systemctl enable --now mosquitto
```

##### Application Compilation
```bash
git clone https://github.com/u7i/teltonika-test-task
cd teltonika-test-task
make all
```

##### Simulator Dependencies Installation
```bash
python -m venv .venv
source .venv/bin/activate
pip install paho-mqtt
```

##### Service Installation (Optional)
```bash
sudo cp ./teltonika_test_task /opt/teltonika_test_task
sudo cp teltonika_test_task.service /etc/systemd/system/
sudo chmod 644 /etc/systemd/system/teltonika_test_task.service
sudo systemctl daemon-reload
```

### Usage
##### Minimal Application Example

The application will start listening for telemetry from the broker at 127.0.0.1:1883. Before starting the program,
check the status of the local broker and start the simulator:

```bash
systemctl status mosquitto
source .venv/bin/activate && python tests/mqtt_simulator.py
```

If the broker is not running, start it with the following command:
```bash
sudo systemctl start mosquitto
```

After this, launch the application:

```bash
./teltonika_test_task
```

##### Full Flags Cheatsheet
```
Usage: ./teltonika_test_task [-H host] [-P port] [-o file] [-b min-bat] [-t max-temp] [-u max-hum] [-h]
    host     - address of the MQTT broker (default localhost)
    port     - port of the MQTT broker (default 1883)
    file     - filename of the dump file for telemetry messages and alerts (optional) 
    min-bat  - LOW_BATTERY alert threshold (in percent, range 0 - 100)
    max-temp - HIGH_TEMPERATURE alert threshold 
    max-hum  - HIGH_HUMIDITY alert threshold (in percent, range 0 - 100) 
```

##### Service Usage
Enable the service:
```
sudo systemctl enable --now teltonika_test_task 
```

After this, check its status:
```bash
sudo systemctl status teltonika_test_task
```

### Testing
For such a small application, manual testing was chosen due to its simplicity. Before each test, ensure that
Mosquitto is running at 127.0.0.1:1883 and that the simulator is sending packets:

```bash
sudo systemctl status mosquitto
source .venv/bin/activate && python tests/mqtt_simulator.py
```

##### Connecting to the Mosquitto broker
Run the application:
```bash
./teltonika_test_task
```

In the output, you should see the following line:
```
I 2026-12-08 21:20:42.686 [mqtt-device-client] The client 'app' is ready to accept telemetry
```

##### Receiving telemetry from multiple devices
Run the application:
```bash
./teltonika_test_task
```

Within 10 seconds, you should see lines in the output similar to the following:
```
I 2026-12-08 21:38:15.259 [main] Received telemetry from the device 'sensor_03': humidity = 47.84 (%); temperature = 37.50 (deg); battery = 18.00 (%)
I 2026-12-08 21:38:15.266 [main] Received telemetry from the device 'sensor_02': humidity = 60.62 (%); temperature = 29.56 (deg); battery = 43.00 (%)
I 2026-12-08 21:38:15.266 [main] Received telemetry from the device 'sensor_01': humidity = 56.31 (%); temperature = 23.94 (deg); battery = 85.00 (%)
```

The values of the device ID, humidity, temperature, and battery fields should correspond to those sent by the simulator
(see its stdout).

##### Alert detection
Run the application, but do not run the simulator for this test:
```bash
./teltonika_test_task
```

In a separate console, run the following commands to manually send telemetry packets:
```bash
mosquitto_pub -t "iot/devices/low-battery/telemetry" -m '{"device_id": "low-battery", "temperature": 24.5, "humidity": 56.2, "battery": 19, "timestamp": 1794301200}'
mosquitto_pub -t "iot/devices/high-temperature/telemetry" -m '{"device_id": "high-temperature", "temperature": 31, "humidity": 56.2, "battery": 30, "timestamp": 1794301200}'
mosquitto_pub -t "iot/devices/high-humidity/telemetry" -m '{"device_id": "high-humidity", "temperature": 24.5, "humidity": 81, "battery": 30, "timestamp": 1794301200}'
```

You should see the following lines in the application output:
```
I 2026-12-08 21:44:41.631 [main] Raised an alert 'HIGH_HUMIDITY' for the device 'high-humidity'
I 2026-12-08 21:44:41.631 [main] Raised an alert 'HIGH_TEMPERATURE' for the device 'high-temperature'
I 2026-12-08 21:44:41.632 [main] Raised an alert 'LOW_BATTERY' for the device 'low-battery'
```

##### Alert publishing
Run the application, but do not run the simulator for this test:
```bash
./teltonika_test_task
```

In a separate console, run the following command to subscribe to the alerts topic:
```bash
mosquitto_sub -t "iot/devices/+/alert"
```

In another separate console, run the following command to manually send a telemetry packet:
```bash
mosquitto_pub -t "iot/devices/low-battery/telemetry" -m '{"device_id": "low-battery", "temperature": 24.5, "humidity": 56.2, "battery": 19, "timestamp": 1794301200}'
```

The `mosquitto_sub` command should show the following line:
```
{"device_id":"low-battery","alert":"LOW_BATTERY","value":19,"timestamp":1796759378}
```

##### Malformed requests
Run the application, but do not run the simulator for this test:
```bash
./teltonika_test_task
```

In a separate console, run the following command to manually send a malformed telemetry packet:
```bash
mosquitto_pub -t "iot/devices/low-battery/telemetry" -m '{}'
```

The application should output the following lines:
```bash
E 2026-12-08 21:54:04.684 [mqtt-message-codec] The 'device_id' field is invalid
E 2026-12-08 21:54:04.684 [mqtt-device-client] Failed to deserialize message for client 'app' from device 'low-battery'
```

##### Robustness against broker disconnections
Run the application, but do not run the simulator for this test:
```bash
./teltonika_test_task
```

In a separate console, run the following commands to restart the broker:
```bash
sudo systemctl stop mosquitto
sleep 1
sudo systemctl start mosquitto 
```

The application should respond with the following lines:
```
I 2026-12-08 21:56:07.668 [mqtt-device-client] Scheduling the client 'app' reconnection to broker 'localhost:1883' (disconnected due to 'The connection was lost')
... After some time ...
I 2026-12-08 21:56:10.672 [mqtt-device-client] Reconnecting the client 'app' to broker 'localhost:1883' (cooled down)
I 2026-12-08 21:56:10.722 [mqtt-device-client] Subscribing the client 'app' to the telemetry
I 2026-12-08 21:56:10.822 [mqtt-device-client] The client 'app' is ready to accept telemetry
```

##### Graceful shutdown with SIGINT
Run the application, but do not run the simulator for this test:
```bash
./teltonika_test_task
```

After the client has connected to the broker, press Ctrl + C. In the command output, you should see the following lines:
```
I 2026-12-08 22:01:47.482 [main] Ctrl + C detected. The application will exit now
I 2026-12-08 22:01:47.542 [mqtt-device-client] Stopped the client 'app'
```

### Limitations
The main limitation of the application is its speed due to limitations of the polling-based architecture. Another important 
limitation is the impossibility to run 2 instances of the application simultaneously due to the shared client id. Additionally, 
it would be great to invest more time into validating the MQTT client state machine for all corner cases.