#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdatomic.h>

#include "mqtt/mqtt_device_client.h"

#include "devices/device_session_dumper.h"
#include "devices/device_alert_monitor.h"
#include "devices/device_storage.h"
#include "devices/device_utils.h"

#include "utils/time.h"
#include "utils/log.h"
#include "utils/atomic.h"

#define LOG_TAG "main"

struct config_t {
    char* host;
    uint16_t port;

    char* session_dump_file;

    pct_f_t min_battery_level;
    pct_f_t max_humidity;
    deg_f_t max_temperature;
};

static atomic_bool should_exit = false;

static void on_sigint(int) {
    LOGI("Ctrl + C detected. The application will exit now");
    atomic_bool_store(&should_exit, true);
}

static error_t install_sigint_handler() {
    struct sigaction sa = {0};

    sa.sa_handler = on_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    return sigaction(SIGINT, &sa, nullptr) == -1 ? TEL_ERROR : TEL_OK;
}

int main(void) {
    if (install_sigint_handler()) {
        LOGW("Failed to install sigint handler");
    }

    struct config_t config = {
        .host = "localhost",
        .port = 1883,
        .session_dump_file = nullptr,
        .min_battery_level = 20,
        .max_temperature = 30,
        .max_humidity = 80
    };

    // TODO: How to parse CLI arguments (??)

    const mqtt_device_client_config_t client_cfg = {
        .id = "app",
        .reconnection_cooldown = 3,
        .resubscription_cooldown = 3,
        .keep_alive = 60,
        .delay = 50
    };

    const device_alert_monitor_config_t am_cfg = {
        .min_battery_level = config.min_battery_level,
        .max_humidity = config.max_humidity,
        .max_temperature = config.max_temperature
    };

    const mqtt_broker_address_t broker = {
        .host = config.host,
        .port = config.port,
    };

    device_session_dumper_handle_t dumper = nullptr;
    device_alert_monitor_handle_t monitor = nullptr;
    device_storage_handle_t devices = nullptr;
    mqtt_device_client_handle_t client = nullptr;

    if (config.session_dump_file && device_sd_create(config.session_dump_file, &dumper)) {
        LOGE("Failed to create the device session dumper");
        return EXIT_FAILURE;
    }

    if (device_am_create(&am_cfg, &monitor)) {
        LOGE("Failed to create the device alert monitor");
        return EXIT_FAILURE;
    }

    if (device_storage_create(&devices)) {
        LOGE("Failed to create the device storage");
        return EXIT_FAILURE;
    }

    if (mqtt_dc_create(&client_cfg, true, &client)) {
        LOGE("Failed to create the client");
        return EXIT_FAILURE;
    }

    if (mqtt_dc_start(client, &broker)) {
        LOGE("Failed to start the client");
        return EXIT_FAILURE;
    }

    while (!atomic_bool_load(&should_exit)) {
        // LOGI("Client state = %u", mqtt_dc_state(client));

        for (device_measurement_t measurement = {0}; mqtt_dc_poll_measurement(client, &measurement); free(measurement.device_id)) {
            LOGI(
                "Received telemetry from the device '%s': humidity = %.2f (%); temperature = %.2f (deg); battery = %.2f (%)",
                measurement.device_id, measurement.humidity, measurement.temperature, measurement.battery_level
            )

            if (device_storage_add_measurement(devices, &measurement)) {
                LOGW("Failed to register device '%s' measurement", measurement.device_id);
            }

            if (dumper && device_sd_add_measurement(dumper, &measurement)) {
                LOGW("Failed to dump the device '%s' measurement", measurement.device_id);
            }

            // Detect alerts
            if (device_am_add_measurement(monitor, &measurement)) {
                LOGW("Failed to detect alerts from the device '%s' measurement", measurement.device_id);
            }

            for (device_alert_t alert = {0}; device_am_poll_alert(monitor, &alert); free(alert.device_id)) {
                LOGI("Raised an alert '%s' for the device '%s'", device_alert_type_to_str(alert.type), alert.value, alert.device_id);

                if (dumper && device_sd_add_alert(dumper, &alert)) {
                    LOGW("Failed to dump the device '%s' alert", alert.device_id);
                }

                if (mqtt_dc_publish_alert(client, &alert)) {
                    LOGW("Failed to publish the device '%s' alert", alert.device_id);
                }
            }

        }

        sleep_ms(50);
    }

    mqtt_dc_stop(client);
    return EXIT_SUCCESS;
}