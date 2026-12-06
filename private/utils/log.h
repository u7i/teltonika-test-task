// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "utils/log.h"

#include <stdarg.h>
#include <pthread.h>

static pthread_mutex_t p_console_sink_lock = PTHREAD_MUTEX_INITIALIZER;

static void p_log_message(const char* level, const char* tag, const char* fmt, va_list args);
static void p_console_sink(const char* level, struct timespec time, const char* tag, const char* text);