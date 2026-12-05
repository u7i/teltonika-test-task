// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "utils/log_file_sink.h"

#include <pthread.h>
#include <stdio.h>

#define LOG_TAG "log-file-sink"

struct log_file_sink_t {
    FILE* fd;
    pthread_mutex_t lock;
};

void p_log_sink(const char* level, struct timespec time, const char* tag, const char* text, void* arg);