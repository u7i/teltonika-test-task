// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "mqtt/mqtt_device_client.h"

#include <pthread.h>
#include <mosquitto.h>
#include <stdatomic.h>

const char* LOG_TAG = "mqtt-device-client";

const char* p_mqtt_measurements_topic = "iot/devices/+/telemetry";

const char* p_mqtt_measurements_topic_tpl = "iot/devices/%m[^/]/telemetry";
const char* p_mqtt_alerts_topic_tpl = "iot/devices/%s/alert";

struct mqtt_device_client_t {
    struct {
        char* id;
        sec_i32_t reconnection_cooldown;
        sec_i32_t resubscription_cooldown;
        sec_i32_t keep_alive_sec;
        ms_i64_t delay;
    } cfg;

    struct {
        char* host;
        uint16_t port;
    } broker;

    struct mosquitto* mosq;

    _Atomic(mqtt_device_client_state_t) state;

    int subscription_mid;

    ms_i64_t next_connection_at;
    ms_i64_t next_subscription_at;

    struct p_measurement_record_t* measurements;
    struct p_alert_record_t* alerts;

    pthread_mutex_t measurements_mtx;
    pthread_mutex_t alerts_mtx;

    pthread_t worker;
    atomic_bool worker_running;
    atomic_bool worker_should_stop;
};

struct p_alert_record_t {
    device_alert_t value;
    struct p_alert_record_t* next;
};

struct p_measurement_record_t {
    device_measurement_t value;
    struct p_measurement_record_t* next;
};

static void* p_worker(void* arg);

static void p_connect_to_broker(mqtt_device_client_handle_t self);
static void p_on_connected(struct mosquitto* mosq, void* arg, int rc);
static void p_on_connection_failed(mqtt_device_client_handle_t self);

static void p_subscribe_to_measurements(mqtt_device_client_handle_t self);
static void p_on_subscribed(struct mosquitto* mosq, void* arg, int mid, int qos_count, const int* granted_qos);
static void p_on_subscription_failed(mqtt_device_client_handle_t self);

static void p_publish_alert(mqtt_device_client_handle_t self, const device_alert_t* alert);

static void p_kill(mqtt_device_client_handle_t self);
static void p_on_disconnected(struct mosquitto* mosq, void* arg, int rc);
static void p_on_kill_failed(mqtt_device_client_handle_t self);

static void p_on_message_arrived(struct mosquitto* mosq, void* arg, const struct mosquitto_message *msg);

static void p_set_state(mqtt_device_client_handle_t self, mqtt_device_client_state_t state);
static bool p_poll_alert(mqtt_device_client_handle_t self, device_alert_t* alert);
static error_t p_push_measurement(mqtt_device_client_handle_t self, const device_measurement_t* measurement);
