#include "doorbell_button.h"
#include "FreeRTOSConfig.h"

// create adc button
const button_config_t sw2_btn_cfg = {0};
const button_config_t sw3_btn_cfg = {0};
button_handle_t sw2_adc_btn = NULL;
button_handle_t sw3_adc_btn = NULL;


// 基于configTICK_RATE_HZ = 100 (10ms节拍) 的优化配置
// typedef struct {
//     uint16_t detection_ticks;       // 检测节拍数（乘以10ms）
//     uint8_t debounce_ticks;         // 去抖动节拍数
//     uint16_t short_press_ticks;     // 短按节拍数
//     uint16_t long_press_ticks;      // 长按节拍数
// } system_aware_config_t;

// // 适用于100Hz系统的配置
// static const system_aware_config_t optimal_config = {
//     .detection_ticks = 1,           // 1个节拍 = 10ms检测间隔
//     .debounce_ticks = 2,            // 2个节拍 = 20ms去抖动
//     .short_press_ticks = 20,        // 20个节拍 = 200ms短按
//     .long_press_ticks = 100,        // 100个节拍 = 1000ms长按
// };

void doorbell_button_init(void)
{
    button_adc_config_t sw2_btn_adc_cfg = {
        .unit_id = ADC_UNIT_1,
        .adc_channel = 7,  
        .button_index = 0,
        .min = 0,
        .max = 500,
    };
    button_adc_config_t sw3_btn_adc_cfg = {
        .unit_id = ADC_UNIT_1,
        .adc_channel = 7,
        .button_index = 1,
        .min = 1500,
        .max = 2000,
    };
   // 按钮配置（转换为毫秒）
    // button_config_t sw2_btn_cfg = {
    //     .long_press_time = optimal_config.long_press_ticks * tick_rate_ms,
    //     .short_press_time = optimal_config.short_press_ticks * tick_rate_ms,
    // };
    // button_config_t sw3_btn_cfg = {
    //     .long_press_time = optimal_config.long_press_ticks * tick_rate_ms,
    //     .short_press_time = optimal_config.short_press_ticks * tick_rate_ms,
    // };
    esp_err_t ret = iot_button_new_adc_device(&sw2_btn_cfg, &sw2_btn_adc_cfg, &sw2_adc_btn);
    ret = iot_button_new_adc_device(&sw3_btn_cfg, &sw3_btn_adc_cfg, &sw3_adc_btn);

    if (NULL == sw2_adc_btn || NULL == sw3_adc_btn )
    {
        ESP_LOGE(TAG, "Button create failed");
    }
}
void doorbell_button_front_register_cb(button_event_t event, button_event_args_t *event_args, button_cb_t cb, void *usr_data)
{
    iot_button_register_cb(sw2_adc_btn, event, NULL, cb,usr_data);
}
void doorbell_button_back_register_cb(button_event_t event, button_event_args_t *event_args, button_cb_t cb, void *usr_data)
{
    iot_button_register_cb(sw3_adc_btn, event, NULL, cb,usr_data);
}
