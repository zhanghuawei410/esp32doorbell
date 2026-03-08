#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_heap_caps.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "string.h"
#include "jpeg_decoder.h"
#include "esp_check.h"

// #include "pretty_effect.h"

void doorbell_lcd_init(void);

void doorbell_lcd_display(uint8_t *image_data);

esp_err_t doorbell_lcd_test(void);
