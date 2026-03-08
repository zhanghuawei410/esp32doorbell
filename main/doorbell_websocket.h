#pragma once
#include "esp_log.h"
#include "esp_websocket_client.h"
#include "esp_event.h"
#include <cJSON.h>

void doorbell_ws_init(void);

void doorbell_ws_start_all(void);

void droobell_ws_stop_all(void);

bool doorbell_ws_is_audio_connected(void);

bool doorbell_ws_is_image_connected(void);

void doorbell_ws_send_audio(uint8_t *data_buffer, uint32_t data_size);

void doorbell_ws_send_image(uint8_t *data_buffer, uint32_t data_size);
