// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "device.h"

/** Returns the names of the device alert type enum members. Returns nullptr when the type is invalid. */
const char* device_alert_type_to_str(device_alert_type_t type);