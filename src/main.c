//
// #include "utils/log.h"
// #include "utils/log_file_sink.h"
//
//
// int main() {
//     log_file_sink_handle_t lfs;
//     lfs_create("./example.txt", &lfs);
//
//     log_set_user_sink(lfs_get_sink(), lfs);
//
//     logi("main", "Hello, world!");
//     logw("main", "Hello, world!");
//     loge("main", "Hello, world!");
//
//     return 0;
// }

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mosquitto.h>

#define BROKER_HOST "localhost"
#define BROKER_PORT 1883
#define TOPIC       "libmosquitto/example/test"

/* Called when the broker responds to our connection request */
void on_connect(struct mosquitto *mosq, void *userdata, int rc) {
    if (rc != 0) {
        fprintf(stderr, "Connection failed: %s\n", mosquitto_connack_string(rc));
        mosquitto_disconnect(mosq);
        return;
    }

    printf("Connected to %s:%d\n", BROKER_HOST, BROKER_PORT);

    /* Subscribe to the topic */
    mosquitto_subscribe(mosq, NULL, TOPIC, 0);

    /* Publish a test message to the same topic */
    const char *payload = "Hello from libmosquitto!";
    mosquitto_publish(mosq, NULL, TOPIC, (int)strlen(payload), payload, 0, false);
}

/* Called when a message arrives on a subscribed topic */
void on_message(struct mosquitto *mosq, void *userdata, const struct mosquitto_message *msg) {
    if (msg->payloadlen > 0) {
        printf("Received on [%s]: %.*s\n", msg->topic, msg->payloadlen, (char *)msg->payload);
    } else {
        printf("Received on [%s]: (empty)\n", msg->topic);
    }

    /* Disconnect after receiving our test message so the program exits cleanly */
    mosquitto_disconnect(mosq);
}

int main(void) {
    mosquitto_lib_init();

    /* Create a new client instance (NULL = auto-generated client ID, true = clean session) */
    struct mosquitto *mosq = mosquitto_new(NULL, true, NULL);
    if (!mosq) {
        fprintf(stderr, "Error: Out of memory.\n");
        mosquitto_lib_cleanup();
        return EXIT_FAILURE;
    }

    mosquitto_connect_callback_set(mosq, on_connect);
    mosquitto_message_callback_set(mosq, on_message);

    /* Connect with a 60-second keepalive */
    int rc = mosquitto_connect(mosq, BROKER_HOST, BROKER_PORT, 60);
    if (rc != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "Unable to connect: %s\n", mosquitto_strerror(rc));
        mosquitto_destroy(mosq);
        mosquitto_lib_cleanup();
        return EXIT_FAILURE;
    }

    /* Blocking network loop; returns after mosquitto_disconnect() is called */
    mosquitto_loop_forever(mosq, -1, 1);

    mosquitto_destroy(mosq);
    mosquitto_lib_cleanup();
    return EXIT_SUCCESS;
}