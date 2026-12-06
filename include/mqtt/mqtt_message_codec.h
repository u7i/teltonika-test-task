// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "devices/device.h"

/** Parses the device measurement from the JSON string received from the MQTT topic. */
int mqtt_mc_deserialize_measurement(const char* message, device_measurement_t* measurement);

/** Serializes the alert into the JSON string that can published to the MQTT topic. */
int mqtt_mc_serialize_alert(const device_alert_t* alert, char** out);