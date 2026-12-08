// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "devices/device_session_dumper.h"
#include "utils/error.h"

#include <stdio.h>

#define LOG_TAG "device-session-dumper"

struct device_session_dumper_t {
    char* filename;
    FILE* fd;
};

static error_t p_dump_string(device_session_dumper_handle_t self, const char* fmt, ...);
