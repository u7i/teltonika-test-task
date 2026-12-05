// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "error.h"
#include "log.h"

typedef struct log_file_sink_t* log_file_sink_handle_t;

/**
 * Creates a new file sink which points to the file at the given path.
 * If the file does not exist, it will be automatically created.
 *
 * @warning If the log file will be removed during the sink lifetime, the logger will not reattach to the new inode
 *          and will continue to write into the deleted file.
 */
int lfs_create(const char* filename, log_file_sink_handle_t* handle);

/** Destroys the sink. */
void lfs_destroy(log_file_sink_handle_t* self);

/** Returns the underlying sink. */
log_sink_t lfs_get_sink();
