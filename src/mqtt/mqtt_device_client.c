// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/mqtt/mqtt_device_client.h"

#include "mqtt/mqtt_message_codec.h"

#include "utils/macro.h"
#include "utils/error.h"
#include "utils/atomic.h"

#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "utils/time.h"

error_t mqtt_dc_create(const mqtt_device_client_config_t* cfg, bool init_lib, mqtt_device_client_handle_t* handle) {
    CHECK(cfg, TEL_INVAL, "The given config is null");
    CHECK(handle, TEL_INVAL, "The output handle is null");
    CHECK(cfg->id, TEL_INVAL, "The given config id is null");

    int error = 0;

    if (init_lib && mosquitto_lib_init()) {
        LOGE("Failed to initialize libmosquitto");
        return TEL_ERROR;
    }

    mqtt_device_client_handle_t self = calloc(1, sizeof(struct mqtt_device_client_t));
    CHECK_GOTO_FULL(self, release_lib, TEL_NOMEM, "Failed to allocate the handle for client '%s'", cfg->id);

    // Make a deep copy of the config to ensure the ownership of the resources
    self->cfg.id = strdup(cfg->id);
    CHECK_GOTO_FULL(self->cfg.id, free_handle, TEL_NOMEM, "Failed to duplicate the ID for client '%s'", cfg->id);

    self->cfg.delay = cfg->delay;
    self->cfg.keep_alive_sec = cfg->keep_alive;
    self->cfg.reconnection_cooldown = cfg->reconnection_cooldown;
    self->cfg.resubscription_cooldown = cfg->resubscription_cooldown;

    // Allocate resources needed for the queues
    CHECK_GOTO_FULL(
        !pthread_mutex_init(&self->measurements_mtx, nullptr),
        free_cfg, TEL_NOMEM, "Failed to allocate measurements mutex for client '%s'", cfg->id
    );

    CHECK_GOTO_FULL(
        !pthread_mutex_init(&self->alerts_mtx, nullptr),
        free_measurements_mtx, TEL_NOMEM, "Failed to allocate alerts mutex for client '%s'", cfg->id
    );

    // Build the mosquitto client
    self->mosq = mosquitto_new(cfg->id, false, self);
    CHECK_GOTO_FULL(self->mosq, free_alerts_mtx, TEL_ERROR, "Failed to create the mosquitto client '%s'", cfg->id);

    mosquitto_connect_callback_set(self->mosq, p_on_connected);
    mosquitto_subscribe_callback_set(self->mosq, p_on_subscribed);
    mosquitto_disconnect_callback_set(self->mosq, p_on_disconnected);
    mosquitto_message_callback_set(self->mosq, p_on_message_arrived);

    *handle = self;
    return TEL_OK;

free_alerts_mtx:
    pthread_mutex_destroy(&self->alerts_mtx);

free_measurements_mtx:
    pthread_mutex_destroy(&self->measurements_mtx);

free_cfg:
    free(self->cfg.id);

free_handle:
    free(self);

release_lib:
    if (init_lib) {
        mosquitto_lib_cleanup();
    }

    return error;
}

void mqtt_dc_destroy(mqtt_device_client_handle_t* self, bool free_lib) {
    if (!self || !*self) {
        return;
    }

    if (atomic_bool_load(&(*self)->worker_running)) {
        atomic_bool_store(&(*self)->worker_should_stop, true);
        pthread_join((*self)->worker, nullptr);
    }

    for (device_measurement_t m = {0}; mqtt_dc_poll_measurement(*self, &m); ) {
        free(m.device_id);
    }

    for (device_alert_t a = {0}; p_poll_alert(*self, &a); ) {
        free(a.device_id);
    }

    pthread_mutex_destroy(&(*self)->alerts_mtx);
    pthread_mutex_destroy(&(*self)->measurements_mtx);

    free((*self)->cfg.id);
    free((*self)->broker.host);

    mosquitto_destroy((*self)->mosq);

    free(*self);
    *self = nullptr;

    if (free_lib) {
        mosquitto_lib_cleanup();
    }
}

error_t mqtt_dc_start(mqtt_device_client_handle_t self, const mqtt_broker_address_t* broker) {
    CHECK(broker, TEL_INVAL, "The given broker is null");
    CHECK(broker->host, TEL_INVAL, "The given broker host is null");
    CHECK(!atomic_bool_load(&self->worker_running), TEL_ERROR, "The client is already running");

    free(self->broker.host);
    self->broker.host = strdup(broker->host);
    CHECK(self->broker.host, TEL_NOMEM, "Failed to copy the broker's host");

    self->broker.port = broker->port;
    self->worker_should_stop = false;

    // Start the thread
    CHECK_GOTO(
        !pthread_create(&self->worker, nullptr, p_worker, self),
        abort_start, "Failed to start the worker thread for client '%s'", self->cfg.id
    );

    while (!atomic_bool_load(&self->worker_running)) {
        sched_yield();
    }

    LOGI("Started the client '%s' with the broker '%s:%u'", self->cfg.id, self->broker.host, self->broker.port);
    return TEL_OK;

abort_start:
    self->state = MQTT_DC_IDLING;
    return TEL_ERROR;
}

error_t mqtt_dc_stop(mqtt_device_client_handle_t self) {
    CHECK(atomic_bool_load(&self->worker_running), TEL_ERROR, "The client '%s' has already stopped", self->cfg.id);

    atomic_bool_store(&self->worker_should_stop, true);
    pthread_join(self->worker, nullptr);

    return TEL_OK;
}

error_t mqtt_dc_publish_alert(mqtt_device_client_handle_t self, const device_alert_t* alert) {
    CHECK(alert, TEL_INVAL, "The given alert is null");
    CHECK(alert->device_id, TEL_INVAL, "The given alert device-id is null");

    struct p_alert_record_t* root = calloc(1, sizeof(struct p_alert_record_t));
    CHECK(root, TEL_NOMEM, "Failed to allocate the memory for the new alert");

    char* device_id_copy = strdup(alert->device_id);
    CHECK_GOTO(device_id_copy, free_record, "Failed to copy the alert device id");

    root->value = (device_alert_t){
        .device_id = device_id_copy,
        .type = alert->type,
        .value = alert->value,
        .timestamp = alert->timestamp
    };

    pthread_mutex_lock(&self->alerts_mtx);
    {
        root->next = self->alerts;
        self->alerts = root;
    }
    pthread_mutex_unlock(&self->alerts_mtx);

    return TEL_OK;

free_record:
    free(root);
    return TEL_NOMEM;
}

bool mqtt_dc_poll_measurement(mqtt_device_client_handle_t self, device_measurement_t* measurement) {
    CHECKW(measurement, false, "The given measurement is null");
    struct p_measurement_record_t* root = nullptr;

    pthread_mutex_lock(&self->measurements_mtx);
    {
        if (self->measurements) {
            root = self->measurements;
            self->measurements = self->measurements->next;
        }
    }
    pthread_mutex_unlock(&self->measurements_mtx);

    if (!root) {
        return false;
    }

    *measurement = root->value;
    free(root);
    return true;
}

mqtt_device_client_state_t mqtt_dc_state(mqtt_device_client_handle_t self) {
    const _Atomic(mqtt_device_client_state_t) state = __atomic_load_n(&self->state, __ATOMIC_SEQ_CST);
    return state;
}


static void* p_worker(void* arg) {
    // From the perspective of performance it would be better to implement the even-driven
    // architecture, but for this application a simple poll would be enough
    mqtt_device_client_handle_t self = arg;
    device_alert_t alert = {0};

    self->state = MQTT_DC_CONNECTING;
    atomic_bool_store(&self->worker_running, true);

    p_connect_to_broker(self);

    for (uint8_t i = 0; i < 2; i += mqtt_dc_state(self) == MQTT_DC_IDLING) {
        if (self->state != MQTT_DC_IDLING && atomic_bool_load(&self->worker_should_stop)) {
            p_kill(self);
        }

        // "Timer" action
        if (mqtt_dc_state(self) == MQTT_DC_AWAITING_RECONNECTION && now_utc_ms() > self->next_connection_at) {
            p_set_state(self, MQTT_DC_CONNECTING);
            LOGI("Reconnecting the client '%s' to broker '%s:%u' (cooled down)", self->cfg.id, self->broker.host, self->broker.port);
            p_connect_to_broker(self);
        }

        if (mqtt_dc_state(self) == MQTT_DC_AWAITING_RESUBSCRIPTION && now_utc_ms() > self->next_subscription_at) {
            p_set_state(self, MQTT_DC_SUBSCRIBING);
            LOGI("Resubscribing the client '%s' to measurements (cooled down)", self->cfg.id);
            p_subscribe_to_measurements(self);
        }

        // "New alert" action
        if (mqtt_dc_state(self) == MQTT_DC_RUNNING && p_poll_alert(self, &alert)) {
            p_publish_alert(self, &alert);
            free(alert.device_id);
        }

        mosquitto_loop(self->mosq, 0, 1); // ignore errors as the state machine is driven by callbacks
        sleep_ms(self->cfg.delay);
    }

    atomic_bool_store(&self->worker_running, false);
    return nullptr;
}


static void p_connect_to_broker(mqtt_device_client_handle_t self) {
    assert(mqtt_dc_state(self) == MQTT_DC_CONNECTING);

    CHECKW_GOTO(
        !mosquitto_connect(self->mosq, self->broker.host, self->broker.port, (int)self->cfg.keep_alive_sec),
        fail, "Failed to init the client '%s' connection to the broker", self->cfg.id
    );

    return;

fail:
    p_on_connection_failed(self);
}

static void p_on_connected(struct mosquitto*, void* arg, int rc) {
    mqtt_device_client_handle_t self = arg;

    CHECKW_VOID(mqtt_dc_state(self) == MQTT_DC_CONNECTING, "Received unexpected connection for the client '%s'", self->cfg.id);
    CHECKW_GOTO(!rc, fail, "Failed to connect the client '%s' to the broker due to '%s'", self->cfg.id, mosquitto_connack_string(rc));

    p_set_state(self, MQTT_DC_SUBSCRIBING);
    LOGI("Subscribing the client '%s' to the measurements", self->cfg.id);

    p_subscribe_to_measurements(self);
    return;

fail:
    p_on_connection_failed(self);
}

static void p_on_connection_failed(mqtt_device_client_handle_t self) {
    self->next_connection_at = now_utc_ms() + 1000*self->cfg.reconnection_cooldown;
    p_set_state(self, MQTT_DC_AWAITING_RECONNECTION);
}


static void p_subscribe_to_measurements(mqtt_device_client_handle_t self) {
    assert(mqtt_dc_state(self) == MQTT_DC_SUBSCRIBING);

    CHECKW_GOTO(
        !mosquitto_subscribe(self->mosq, &self->subscription_mid, p_mqtt_measurements_topic, 1),
        fail, "Failed to init the client '%s' subscription", self->cfg.id
    );

    return;

fail:
    p_on_subscription_failed(self);
}

static void p_on_subscribed(struct mosquitto*, void* arg, int mid, int qos_count, const int* granted_qos) {
    mqtt_device_client_handle_t self = arg;

    CHECK_VOID(
        mqtt_dc_state(self) == MQTT_DC_SUBSCRIBING && mid == self->subscription_mid,
        "Received unexpected subscription for the client '%s'", self->cfg.id
    );

    CHECKW_GOTO(qos_count, retry, "Received incorrect response for client '%s' subscription", self->cfg.id);
    CHECKW_GOTO(granted_qos[0] < 128, retry, "The broker rejected client '%s' subscription due to '%s'", self->cfg.id, mosquitto_reason_string(granted_qos[0]));

    if (granted_qos[0] == 0) {
        LOGW("The broker rejected the QoS level 1 for the client '%s'", self->cfg.id);
    }

    LOGI("The client '%s' is ready to accept measurements", self->cfg.id);
    p_set_state(self, MQTT_DC_RUNNING);
    return;

retry:
    p_on_subscription_failed(self);
}

static void p_on_subscription_failed(mqtt_device_client_handle_t self) {
    self->next_subscription_at = now_utc_ms() + 1000*self->cfg.resubscription_cooldown;
    p_set_state(self, MQTT_DC_AWAITING_RESUBSCRIPTION);
}


static void p_publish_alert(mqtt_device_client_handle_t self, const device_alert_t* alert) {
    char* topic = nullptr;
    CHECKW_VOID(
        asprintf(&topic, p_mqtt_alerts_topic_tpl, alert->device_id) != -1,
        "Failed to format the topic for client '%s' device '%s' alert", self->cfg.id, alert->device_id
    );

    char* payload = nullptr;
    uint32_t payload_len = 0;

    CHECKW_GOTO(
        !mqtt_mc_serialize_alert(alert, &payload, &payload_len),
        free_topic, "Failed to format the alert for client '%s' device '%s'", self->cfg.id, alert->device_id
    );

    CHECKW_GOTO(
        !mosquitto_publish(self->mosq, nullptr, topic, (int)payload_len, payload, 1, false),
        free_payload, "Failed init to device '%s' alert publishing for client '%s'", alert->device_id, self->cfg.id
    );

    free(topic);
    free(payload);
    return;

free_payload:
    free(payload);

free_topic:
    free(topic);
}

static void p_kill(mqtt_device_client_handle_t self) {
    assert(mqtt_dc_state(self) != MQTT_DC_IDLING);

    if (mqtt_dc_state(self) == MQTT_DC_AWAITING_RECONNECTION) {
        // We can immediately kill the connection without waiting for the cooldown to elapse
        p_set_state(self, MQTT_DC_IDLING);
        return;
    }

    // Trigger shutdown by issuing an intentional disconnect
    CHECKW_GOTO(
        !mosquitto_disconnect(self->mosq),
        kill, "Failed to init the client '%s' disconnection properly. Killing it", self->cfg.id
    );

    return;

kill:
    p_on_kill_failed(self);
}

static void p_on_disconnected(struct mosquitto*, void* arg, int rc) {
    mqtt_device_client_handle_t self = arg;

    CHECK_VOID(
        mqtt_dc_state(self) != MQTT_DC_IDLING && mqtt_dc_state(self) != MQTT_DC_AWAITING_RECONNECTION,
        "Received unexpected disconnection for the client '%s'", self->cfg.id
    );

    self->next_connection_at = now_utc_ms() + 1000*self->cfg.reconnection_cooldown;
    p_set_state(self, MQTT_DC_AWAITING_RECONNECTION);

    if (rc) {
        LOGI(
            "Scheduling the client '%s' reconnection to broker '%s:%u' (disconnected due to '%s')",
            self->cfg.id, self->broker.host, self->broker.port, mosquitto_strerror(rc)
        );
    } else {
        p_set_state(self, MQTT_DC_IDLING);
        LOGI("Stopped the client '%s'", self->cfg.id);
    }
}

static void p_on_kill_failed(mqtt_device_client_handle_t self) {
    p_set_state(self, MQTT_DC_IDLING); // forcefully quit
}


static void p_on_message_arrived(struct mosquitto*, void* arg, const struct mosquitto_message *msg) {
    mqtt_device_client_handle_t self = arg;
    CHECK_VOID(mqtt_dc_state(self) != MQTT_DC_IDLING, "Discarding a message for idling client '%s'", self->cfg.id);

    char* topic_dev_id = nullptr;
    device_measurement_t measurement = {0};

    CHECK_VOID(
        sscanf(msg->topic, p_mqtt_measurements_topic_tpl, &topic_dev_id) >= 0,
        "Failed to parse the topic id '%s' for client '%s'", msg->topic, self->cfg.id
    );

    CHECK_GOTO(
        !mqtt_mc_deserialize_measurement(msg->payload, msg->payloadlen, &measurement),
        free_topic_id, "Failed to deserialize message for client '%s' from device '%s'", self->cfg.id, topic_dev_id
    );

    CHECK_GOTO(
        topic_dev_id && strcmp(topic_dev_id, measurement.device_id) == 0,
        free_all, "Mismatch between the topic id and measurement device id '%s' for client '%s'", measurement.device_id, self->cfg.id
    );

    // The message does not have field which can be used as a stable ID, so if the broker sends several message they
    // all will be recorded.
    CHECK_GOTO(
        !p_push_measurement(self, &measurement),
        free_all, "Failed to store the measurement from the device '%s' for client '%s'", measurement.device_id, self->cfg.id
    );

free_all:
    free(measurement.device_id);

free_topic_id:
    free(topic_dev_id);
}


static void p_set_state(mqtt_device_client_handle_t self, mqtt_device_client_state_t state) {
    __atomic_store_n(&self->state, state, __ATOMIC_SEQ_CST);
}

static bool p_poll_alert(mqtt_device_client_handle_t self, device_alert_t* alert) {
    CHECKW(alert, false, "The given alert is null");
    struct p_alert_record_t* root = nullptr;

    pthread_mutex_lock(&self->alerts_mtx);
    {
        if (self->alerts) {
            root = self->alerts;
            self->alerts = self->alerts->next;
        }
    }
    pthread_mutex_unlock(&self->alerts_mtx);

    if (!root) {
        return false;
    }

    *alert = root->value;
    free(root);
    return true;
}

static error_t p_push_measurement(mqtt_device_client_handle_t self, const device_measurement_t* measurement) {
    CHECK(measurement, TEL_INVAL, "The given measurement is invalid");

    struct p_measurement_record_t* root = calloc(1, sizeof(struct p_measurement_record_t));
    CHECK(root, TEL_NOMEM, "Failed to allocate the memory for the new measurement");

    char* device_id_copy = strdup(measurement->device_id);
    CHECK_GOTO(device_id_copy, free_record, "Failed to copy the measurement device id");

    // Take ownership of the measurement
    root->value = (device_measurement_t){
        .device_id = device_id_copy,
        .battery_level = measurement->battery_level,
        .humidity = measurement->humidity,
        .temperature = measurement->temperature,
        .timestamp = measurement->timestamp
    };

    pthread_mutex_lock(&self->measurements_mtx);
    {
        root->next = self->measurements;
        self->measurements = root;
    }
    pthread_mutex_unlock(&self->measurements_mtx);

    return TEL_OK;

free_record:
    free(root);
    return TEL_NOMEM;
}
