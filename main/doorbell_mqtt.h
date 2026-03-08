#pragma once

#include "esp_log.h"
#include "mqtt_client.h"

void doorbell_mqtt_init(void);
typedef void (*mqtt_callback_t)(void);

void doorbell_mqtt_register(mqtt_callback_t cb);
