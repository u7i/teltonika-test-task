// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "devices/device.h"
#include "utils/error.h"

#include <stdint.h>

/** Parses the device measurement from the JSON string received from the MQTT topic. */
error_t mqtt_mc_deserialize_measurement(const char* src, uint32_t len, device_measurement_t* measurement);

/** Serializes the alert into the JSON string that can published to the MQTT topic. */
error_t mqtt_mc_serialize_alert(const device_alert_t* alert, char** out, uint32_t* len);