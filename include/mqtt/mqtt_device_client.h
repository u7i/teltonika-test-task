// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "devices/device.h"
#include "utils/error.h"
#include "utils/time.h"

#include <stdint.h>

typedef struct {
    const char* id;

    sec_i32_t reconnection_cooldown;
    sec_i32_t resubscription_cooldown;
    sec_i32_t republishing_cooldown;
    sec_i32_t keep_alive;

    ms_i64_t delay; ///< Delay should be lower than 500(ms)
} mqtt_device_client_config_t;

typedef struct {
    const char* host;
    uint16_t port;
} mqtt_broker_address_t;

typedef enum {
    MQTT_DC_IDLING = 0,
    MQTT_DC_CONNECTING = 1,
    MQTT_DC_SUBSCRIBING = 2,
    MQTT_DC_RUNNING = 3,
    MQTT_DC_AWAITING_RECONNECTION = 4,
    MQTT_DC_AWAITING_RESUBSCRIPTION = 5
} mqtt_device_client_state_t;

typedef struct mqtt_device_client_t* mqtt_device_client_handle_t;

/** Creates a new MQTT client using the given config. The connection to broker is deferred until the start. */
error_t mqtt_dc_create(const mqtt_device_client_config_t* cfg, bool init_lib, mqtt_device_client_handle_t* handle);

/**
 * Destroys the MQTT client.
 * @warning The client should be stopped before destroying, otherwise the behaviour is undefined.
 */
void mqtt_dc_destroy(mqtt_device_client_handle_t* self, bool free_lib);

/** Requests the start of the client. */
error_t mqtt_dc_start(mqtt_device_client_handle_t self, const mqtt_broker_address_t* broker);

/** Requests the stop of the client. */
error_t mqtt_dc_stop(mqtt_device_client_handle_t self);

/** Schedules an alert for publishing. */
error_t mqtt_dc_publish_alert(mqtt_device_client_handle_t self, const device_alert_t* alert);

/** Polls a previously received measurement. Transfer ownership to the calling side. */
bool mqtt_dc_poll_measurement(mqtt_device_client_handle_t self, device_measurement_t* measurement);

/** Returns the current state of the client. */
mqtt_device_client_state_t mqtt_dc_state(mqtt_device_client_handle_t self);