#pragma once
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "esp_log.h"
#include "esp_err.h"


// Numbers of the LED in the strip
#define LED_STRIP_LED_COUNT 2
#define LED_STRIP_MEMORY_BLOCK_WORDS 0 // let the driver choose a proper memory block size automatically
// GPIO assignment
#define LED_STRIP_GPIO_PIN  46

void doorbell_ws2812_init(void);

void doorbell_ws2812_on(void);

void doorbell_ws2812_off(void);

void doorbell_ws2812_toggle(void);
