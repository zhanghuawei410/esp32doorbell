#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "doorbell_button.h"
#include "doorbell_ws2812.h"
#include "doorbell_codec.h"
#include "doorbell_wifi.h"
#include "doorbell_lcd.h"
#include "doorbell_camera.h"
#include "string.h"
#include "doorbell_mqtt.h"
#include "doorbell_websocket.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"


// 创建一个事件标志组 维护我所有的业务逻辑
EventGroupHandle_t doorbell_event_group = NULL;
#define LCD_STREAMING_BIT BIT0
#define WS_STREAMINGT_BIT BIT1
// 创建两个二值信号量
SemaphoreHandle_t new_fb_sema = NULL;
SemaphoreHandle_t ws_streaming_complete_sema = NULL;

camera_fb_t* fb = NULL;
uint8_t* rgb565buf = NULL;
uint8_t audio_buffer[2048];
// 收到switch 命令的时候， 才会调用的函数
void mqtt_cb(void)
{
    // 测试阶段 测试收到switch
    doorbell_ws2812_toggle();
    // 获取事件标志组 当面的 bit位
    EventBits_t bits = xEventGroupGetBits(doorbell_event_group);
    if (bits & WS_STREAMINGT_BIT) // 如果原始值是1
    {
        xEventGroupClearBits(doorbell_event_group,WS_STREAMINGT_BIT);
        // 连接websocket
        doorbell_ws_start_all();
        ESP_LOGI("main","websocket connected");
    }else
    {
        xEventGroupSetBits(doorbell_event_group,WS_STREAMINGT_BIT);
        // 断开websocket
        doorbell_ws_start_all();
        ESP_LOGI("main","websocket disconnected");

    }
}

// 音频推流任务，将esp32上的音频数据，通过websocket 发给服务器
void audio_stream_task(void *pvParameters)
{
    while (1)
    {
        // 等待音频推流  注意 这里不要接收到后进行清零 也就是第三个参数一定要输false，清零的工作 交给mqtt_cb 回调函数进行处理
        xEventGroupWaitBits(doorbell_event_group,WS_STREAMINGT_BIT,pdFALSE,pdFALSE,portMAX_DELAY);
        // 上面是阻塞的 走到下面说明 可以进行音频推流
        // 先判断 websocket 是否连接
        if (doorbell_ws_is_audio_connected())
        {
            // 读取麦克风数据
            doorbell_codec_record(audio_buffer,2048);
            // 发送出去
            doorbell_ws_send_audio(audio_buffer,2048);
        }else
        {
            // 防止websockt 没有连接的时候，while进入死循环，cpu占用虚高
            vTaskDelay(1000 / portTICK_PERIOD_MS);
            ESP_LOGI("MAIN","websocket not connected");
        }
    }
}


void button_cb(void *button_handle, void *usr_data)
{
    uint8_t event = (uint8_t)usr_data;
    if (event == 1)
    {
        ESP_LOGI(TAG,"sw2 signal pressed");

        doorbell_codec_play_menling();
        doorbell_ws2812_on();
    }else if (event == 2)
    {
        ESP_LOGI(TAG,"sw3 signal pressed");
        // 按键按下 这个时候不需要 走网络，直接将图像的缓存显示到LCD
        // 为什么不需要走网络，按键按下说明家里的主任就在门口，可与直接将图像显示lcd上
        EventBits_t bits = xEventGroupGetBits(doorbell_event_group);
        if (bits & LCD_STREAMING_BIT) // 如果原始值是1
        {
            xEventGroupClearBits(doorbell_event_group, LCD_STREAMING_BIT);
        }
        else
        {
            xEventGroupSetBits(doorbell_event_group, LCD_STREAMING_BIT);
        }
        doorbell_ws2812_off();
    }else if (event == 3)
    {
        ESP_LOGI(TAG,"sw3 long pressed");
        doorbell_ws2812_toggle();
        doorbell_wifi_reset_provisioning();
    }
}
void image_slave_ws_streaming_task(void *pvParameters)
{
    while (1)
    {
        // 等待 如果有就task
        xSemaphoreTake(new_fb_sema, portMAX_DELAY);
        if (doorbell_ws_is_image_connected())
        {
            doorbell_ws_send_image(fb->buf, fb->len);
        }
        // 推流完成 释放 信号量2
        xSemaphoreGive(ws_streaming_complete_sema);
    }
}
void image_streaming_task(void *pvParameters)
{
    while (1)
    {
        // 阻塞等待
        EventBits_t bits = xEventGroupWaitBits(doorbell_event_group, LCD_STREAMING_BIT | WS_STREAMINGT_BIT, pdFALSE, pdFALSE, portMAX_DELAY);
        // 先读出 camera当中的  图像数据 
        // ESP_LOGI("main","获取图像数据");
       fb = doorbell_camera_capture();
       // 拿到新的图片 就give
       if (bits & WS_STREAMINGT_BIT)
       {    
            xSemaphoreGive(new_fb_sema);
       }

       // 在判断给 lcd 显示 还是给 wwebsocket 显示
       if (bits & LCD_STREAMING_BIT)
       {
            // 将camera 获取的 jpeg 数据 转换成 rgb565
            doorbell_camera_jpeg2rgb565(fb->buf, fb->len, rgb565buf);
            doorbell_lcd_display(rgb565buf);
       }
       if (bits & WS_STREAMINGT_BIT)
       {
            xSemaphoreTake(ws_streaming_complete_sema, pdTICKS_TO_MS(500));
       }
        doorbell_camera_return_fb(fb);
    }
}

void app_main(void)
{

    // 创建所有任务见 通讯的对象
    doorbell_event_group = xEventGroupCreate();
    doorbell_button_init();
    new_fb_sema = xSemaphoreCreateBinary();
    ws_streaming_complete_sema = xSemaphoreCreateBinary();

    //1. 注册按键回调
    doorbell_button_front_register_cb(BUTTON_SINGLE_CLICK, NULL, button_cb, (void *)1);
    doorbell_button_back_register_cb(BUTTON_SINGLE_CLICK, NULL, button_cb, (void *)2);
    doorbell_button_back_register_cb(BUTTON_LONG_PRESS_START, NULL, button_cb, (void *)3);
    ESP_LOGI("MAIN", "Initializing WS2812...");
    doorbell_ws2812_init();
    // wifi 初始化
    doorbell_wifi_init();
    // 最后初始化涉及I2C的组件
    doorbell_codec_init();
    // 注册mqtt cb
    doorbell_mqtt_register(mqtt_cb);
    // 初始化mqtt
    doorbell_mqtt_init();
    // 初始化wbsocket
    doorbell_ws_init();
    // lcd初始化
    doorbell_lcd_init();
    // // camera 初始化 
    doorbell_camera_init();
    // //2. 申请照片缓冲区
    rgb565buf = (uint8_t *)heap_caps_malloc(320 * 240 * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    // camera_fb_t * pic;

    // // 3.开始创建业务相关的任务
    // // 3.1 创建音频推流任务
    xTaskCreate(audio_stream_task, "audio_stream_task", 4096, NULL, 5, NULL);
    xTaskCreate(image_streaming_task, "image_streaming_task", 4096, NULL, 5, NULL);
    xTaskCreate(image_slave_ws_streaming_task, "image_slave_ws_streaming_task", 4096, NULL, 5, NULL);

    // while (1)
    // {
    //     // pic = doorbell_camera_capture();
    //     // if (pic != NULL) {
    //     //     doorbell_camera_jpeg2rgb565(pic->buf, pic->len, rgb565buf);
    //     //     doorbell_camera_return_fb(pic);
    //     //     doorbell_lcd_display(rgb565buf);
    //     // } else {
    //     //     ESP_LOGW("MAIN", "Failed to capture image");
    //     // }
    //     // 录音功能
    //     // doorbell_codec_record(buf,1024);
    //     // doorbell_codec_play(buf,1024);
    //     vTaskDelay(1000 / portTICK_PERIOD_MS);
    // }
}
