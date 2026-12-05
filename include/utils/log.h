// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include <time.h>

/** The sink for the log messages. Should not use any log methods internally. */
typedef void(*log_sink_t)(const char* level, struct timespec time, const char* tag, const char* text, void* arg);

/** Prints the info message. */
void logi(const char* tag, const char* fmt, ...);

/** Prints the warning message. */
void logw(const char* tag, const char* fmt, ...);

/** Prints the error message. */
void loge(const char* tag, const char* fmt, ...);

/** Sets an additional user sink in addition to the existing console one. */
void log_set_user_sink(log_sink_t sink, void* arg);
