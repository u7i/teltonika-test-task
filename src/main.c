// #include "devices/device_alert_monitor.h"
// #include "devices/device_storage.h"
//
// #include "utils/log.h"
// #include "devices/device_session_dumper.h"
//
// #include <stdlib.h>
// #include <unistd.h>
//
// #define LOG_TAG "main"
//
// int main() {
//     const device_alert_monitor_config_t am_cfg = {
//         .min_battery_level = 20.f,
//         .max_humidity = 80.f,
//         .max_temperature = 30.f
//     };
//
//     device_session_dumper_handle_t dumper = nullptr;
//     device_alert_monitor_handle_t monitor = nullptr;
//     device_storage_handle_t devices = nullptr;
//
//     // Install session dumper (if any provided)
//     if (dsd_create("./example.txt", &dumper)) {
//         LOGE("Failed to create the log file sink");
//         return EXIT_FAILURE;
//     }
//
//     // Create the alert monitor
//     if (dam_create(&am_cfg, &monitor)) {
//         LOGE("Failed to create the log file sink");
//         return EXIT_FAILURE;
//     }
//
//     while (true) {
//         // Read measurement from the MQTT server
//         struct timespec ts = {0};
//         clock_gettime(CLOCK_REALTIME, &ts);
//
//         device_measurement_t measurement = {
//             .device_id = "example_device",
//             .temperature = 31.f,
//             .humidity = 50.f,
//             .battery_level = 123.f,
//             .timestamp = ts.tv_sec
//         };
//
//         // Push to the storage
//         // if (ds_register_measurement(devices, &measurement)) {
//         //     LOGW("Failed to register device '%s' measurement", measurement.device_id);
//         // }
//
//         // Detect alerts
//         if (dam_add_measurement(monitor, &measurement)) {
//             LOGW("Failed to detect alerts from the device '%s' measurement", measurement.device_id);
//         }
//
//         if (dsd_add_measurement(dumper, &measurement)) {
//             LOGW("Failed to dump the device '%s' measurement", measurement.device_id);
//         }
//
//         for (device_alert_t alert = {0}; dam_poll_alert(monitor, &alert);) {
//             LOGI("Raised an alert '%s' for the device '%s'", alert.type, alert.value, alert.device_id);
//
//             if (dsd_add_alert(dumper, &alert)) {
//                 LOGW("Failed to dump the device '%s' alert", alert.device_id);
//             }
//
//             // TODO: Send to the client (how to implement?)
//         }
//
//         sleep(1);
//     }
//
//     return 0;
// }

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdatomic.h>

#include "mqtt/mqtt_device_client.h"

#include "utils/time.h"
#include "utils/log.h"
#include "utils/atomic.h"

#define LOG_TAG "main"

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

struct config_t {
    char* host;
    uint16_t port;

};

int main(void) {
    if (install_sigint_handler()) {
        LOGW("Failed to install sigint handler");
    }

    const mqtt_device_client_config_t client_cfg = {
        .id = "example-client",
        .reconnection_cooldown = 10,
        .resubscription_cooldown = 10,
        .keep_alive = 60,
        .delay = 50
    };

    const mqtt_broker_address_t broker = {
        .host = "localhost",
        .port = 1883,
    };

    const device_alert_t alert = {
        .device_id = "example-device",
        .value = 123.f,
        .type = DEVICE_ALERT_LOW_BATTERY_LEVEL,
        .timestamp = 123
    };

    mqtt_device_client_handle_t client;

    if (mqtt_dc_create(&client_cfg, true, &client)) {
        LOGE("Failed to create the client");
        return 1;
    }

    if (mqtt_dc_start(client, &broker)) {
        LOGE("Failed to create the client");
        return 1;
    }

    while (!atomic_bool_load(&should_exit)) {
        LOGI("Client state = %u", mqtt_dc_state(client));

        for (device_measurement_t measurement = {0}; mqtt_dc_poll_measurement(client, &measurement); ) {
            LOGI(
                "Received telemetry from the device '%s': humidity = %.2f (deg); temperature = %.2f (deg); battery = %.2f (%)",
                measurement.device_id, measurement.humidity, measurement.temperature, measurement.battery_level
            )
        }

        mqtt_dc_publish_alert(client, &alert);
        sleep_ms(1000);
    }

    mqtt_dc_stop(client);
    return EXIT_SUCCESS;
}