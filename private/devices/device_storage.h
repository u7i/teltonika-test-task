// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "devices/device_storage.h"

#define LOG_TAG "device-storage"

struct device_storage_t {
    device_t* devices;
    uint32_t size;
};
