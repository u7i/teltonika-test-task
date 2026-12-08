// Created by Anton. Part of the Teltonika-Test-Task project
#include "mqtt/mqtt_device_client.h"

#include "devices/device_session_dumper.h"
#include "devices/device_alert_monitor.h"
#include "devices/device_storage.h"
#include "devices/device_utils.h"

#include "utils/time.h"
#include "utils/log.h"
#include "utils/atomic.h"
#include "utils/macro.h"

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdatomic.h>
#include <getopt.h>
#include <string.h>

static const char* LOG_TAG = "main";

struct config_t {
    char* host;
    uint16_t port;

    char* session_dump_file;
    sec_i32_t device_stats_printing_interval;
    sec_i32_t device_stalling_threshold;

    pct_f_t min_battery;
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


static error_t populate_config(struct config_t* dst, char opt) {
    if (opt == 'H') {
        char* host = strdup(optarg);
        CHECK(host, TEL_NOMEM, "Failed to copy the host address");

        free(dst->host);
        dst->host = host;
    }

    if (opt == 'P') {
        char *end;
        const long val = strtol(optarg, &end, 10);

        CHECK(*end == '\0' && val >= 1 && val <= 65535, TEL_INVAL, "Invalid port %s", optarg);
        dst->port = (int)val;
    }

    if (opt == 'o') {
        char* dump_filename = strdup(optarg);
        CHECK(dump_filename, TEL_NOMEM, "Failed to copy the session dump filename");

        free(dst->session_dump_file);
        dst->session_dump_file = dump_filename;
    }

    if (opt == 'b') {
        char *end;
        const float val = strtof(optarg, &end);

        CHECK(*end == '\0' && val >= 0.0f && val <= 100.0f, TEL_INVAL, "Invalid min. battery charge %s", optarg);
        dst->min_battery = val;
    }

    if (opt == 't') {
        char *end;
        const float val = strtof(optarg, &end);

        CHECK(*end == '\0', TEL_INVAL, "Invalid max. temperature %s", optarg);
        dst->max_temperature = val;
    }

    if (opt == 'u') {
        char *end;
        const float val = strtof(optarg, &end);

        CHECK(*end == '\0' && val >= 0.0f && val <= 100.0f, TEL_INVAL, "Invalid max. humidity charge %s", optarg);
        dst->max_humidity = val;
    }

    return TEL_OK;
}

static void print_usage(const bool use_stdout, const char* prog) {
    const char* tpl = "Usage: %s [-H host] [-P port] [-o file] [-b min-bat] [-t max-temp] [-u max-hum] [-h]";

    if (use_stdout) {
        LOGI(tpl, prog);
    } else {
        LOGE(tpl, prog);
    }
}


int main(int argc, char* argv[]) {
    if (install_sigint_handler()) {
        LOGW("Failed to install sigint handler");
    }

    struct config_t config = {
        .host = strdup("localhost"),
        .port = 1883,
        .session_dump_file = nullptr,
        .device_stats_printing_interval = 60,
        .device_stalling_threshold = 120,
        .min_battery = 20.f,
        .max_temperature = 30.f,
        .max_humidity = 80.f
    };

    CHECK(config.host, EXIT_FAILURE, "Failed to allocate the default host address");

    static const struct option opts[] = {
        {.name = "host", .has_arg = required_argument, .flag = nullptr, .val = 'H'},
        {.name = "port", .has_arg = required_argument, .flag = nullptr, .val = 'P'},
        {.name = "session-dump-file", .has_arg = required_argument, .flag = nullptr, .val = 'o'},
        {.name = "min-battery", .has_arg = required_argument, .flag = nullptr, .val = 'b'},
        {.name = "max-temperature", .has_arg = required_argument, .flag = nullptr, .val = 't'},
        {.name = "max-humidity", .has_arg = required_argument, .flag = nullptr, .val = 'u'},
        {.name = "help", .has_arg = no_argument, .flag = nullptr, .val = 'h'},
        {}
    };

    for (int opt; (opt = getopt_long(argc, argv, "H:P:o:b:t:u:h", opts, nullptr)) != -1; ) {
        if (opt == 'h') {
            print_usage(true, argv[0]);
            goto success_free_host;
        }

        if (opt == '?') {
            print_usage(false, argv[0]);
            goto fail_free_host;
        }

        switch (populate_config(&config, (char)opt)) {
            case TEL_OK:
                break;

            case TEL_INVAL:
                print_usage(false, argv[0]);
                goto fail_free_host;

            default:
                LOGE("Failed to parse the option '%s'", opt);
                goto fail_free_host;
        }
    }


    // Load the application
    const mqtt_device_client_config_t client_cfg = {
        .id = "app",
        .reconnection_cooldown = 3,
        .resubscription_cooldown = 3,
        .keep_alive = 60,
        .delay = 50
    };

    const device_alert_monitor_config_t am_cfg = {
        .min_battery = config.min_battery,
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

    CHECK_GOTO(
        !config.session_dump_file || !device_sd_create(config.session_dump_file, &dumper),
        fail_free_host, "Failed to create the device session dumper"
    );

    CHECK_GOTO(!device_am_create(&am_cfg, &monitor), fail_free_all, "Failed to create the device alert monitor");
    CHECK_GOTO(!device_storage_create(&devices), fail_free_all, "Failed to create the device storage");
    CHECK_GOTO(!mqtt_dc_create(&client_cfg, true, &client), fail_free_all, "Failed to create the client");
    CHECK_GOTO(!mqtt_dc_start(client, &broker), fail_free_all, "Failed to start the client");

    sec_i32_t next_device_stats_printing_at = now_utc_ms() + 1000*config.device_stats_printing_interval;

    while (!atomic_bool_load(&should_exit)) {
        // LOGI("Client state = %u", mqtt_dc_state(client));

        for (device_telemetry_t telemetry = {0}; mqtt_dc_poll_telemetry(client, &telemetry); free(telemetry.device_id)) {
            LOGI(
                "Received telemetry from the device '%s': humidity = %.2f (%); temperature = %.2f (deg); battery = %.2f (%)",
                telemetry.device_id, telemetry.humidity, telemetry.temperature, telemetry.battery
            )

            if (device_storage_add_telemetry(devices, &telemetry)) {
                LOGW("Failed to register device '%s' telemetry", telemetry.device_id);
            }

            if (dumper && device_sd_add_telemetry(dumper, &telemetry)) {
                LOGW("Failed to dump the device '%s' telemetry", telemetry.device_id);
            }

            // Detect alerts
            if (device_am_add_telemetry(monitor, &telemetry)) {
                LOGW("Failed to detect alerts from the device '%s' telemetry", telemetry.device_id);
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

        if (now_utc_ms() >= next_device_stats_printing_at) {
            for (uint32_t i = 0; i < device_storage_size(devices); ++i) {
                const device_t* dev = device_storage_at(devices, i);

                const sec_i32_t since_last_update = now_utc_ms() / 1000 - dev->last_message_at;
                const char* device_type = since_last_update > config.device_stalling_threshold ? "stalled" : "active";

                LOGI(
                    "Tracking %s device '%s'. Reported humidity %.02f(%), temperature %.02f(deg), battery %.02f(%) (%i seconds ago)",
                    device_type, dev->id, dev->humidity, dev->temperature, dev->battery, since_last_update
                );
            }

            next_device_stats_printing_at = now_utc_ms() + 1000*config.device_stats_printing_interval;
        }

        sleep_ms(50);
    }

    mqtt_dc_stop(client);

    device_am_destroy(&monitor);
    device_storage_destroy(&devices);
    device_sd_destroy(&dumper);
    mqtt_dc_destroy(&client, true);

success_free_host:
    free(config.host);
    free(config.session_dump_file);
    return EXIT_SUCCESS;

fail_free_all:
    device_am_destroy(&monitor);
    device_storage_destroy(&devices);
    device_sd_destroy(&dumper);
    mqtt_dc_destroy(&client, true);

fail_free_host:
    free(config.host);
    free(config.session_dump_file);
    return EXIT_FAILURE;
}