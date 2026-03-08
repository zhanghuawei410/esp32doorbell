#include "doorbell_websocket.h"
#include "sdkconfig.h"
#include "doorbell_codec.h"
esp_websocket_client_handle_t audio_client_handle;
esp_websocket_client_handle_t image_client_handle;

static const char *TAG = "websocket";
static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;
    // 接受传递过来的参数
    esp_websocket_client_handle_t current_client = (esp_websocket_client_handle_t)handler_args;
    switch (event_id) {
    case WEBSOCKET_EVENT_BEGIN:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_BEGIN %s",current_client == audio_client_handle ? "audio" : "image");
        break;
    case WEBSOCKET_EVENT_CONNECTED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_CONNECTED %s",current_client == audio_client_handle ? "audio" : "image");
        break;
    case WEBSOCKET_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_DISCONNECTED %s",current_client == audio_client_handle ? "audio" : "image");
        break;
    case WEBSOCKET_EVENT_DATA:
        // ESP_LOGI(TAG, "WEBSOCKET_EVENT_DATA %s",current_client == audio_client_handle ? "audio" : "image");
        // ESP_LOGI(TAG, "Received opcode=%d", data->op_code);
        // 接收到是 视频数据 或者 不是二进制数据 直接不处理
        if (current_client == image_client_handle || data->op_code != 0x02)
        {
            break;
        }
        // ESP_LOGI(TAG,"this is binary");
        // 传输过来的 音频 esp32进行播放
         // 只有传过来的数据是二进制数据，并且是音频client的时候，才进行处理转发
        doorbell_codec_play(data->data_ptr, data->data_len);
        break;
    case WEBSOCKET_EVENT_ERROR:
        ESP_LOGW(TAG, "WEBSOCKET_EVENT_ERROR %s",current_client == audio_client_handle ? "audio" : "image");
        break;
    case WEBSOCKET_EVENT_FINISH:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_FINISH %s",current_client == audio_client_handle ? "audio" : "image");
        break;
    }
}
void doorbell_ws_init(void)
{
    esp_websocket_client_config_t audio_websocket_cfg = {
        .uri = CONFIG_WS_URL "/ws/esp_audio"
    };
    esp_websocket_client_config_t image_websocket_cfg = {
        .uri =  CONFIG_WS_URL "/ws/esp_image"
        // .uri =  "ws://192.168.137.1:8083 /ws/esp_image"
    };
    // 初始化两个客户端，并返回客户端句柄
   audio_client_handle = esp_websocket_client_init(&audio_websocket_cfg);
   image_client_handle = esp_websocket_client_init(&image_websocket_cfg);
   // 注册回调函数
    esp_websocket_register_events(audio_client_handle, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)audio_client_handle);
    esp_websocket_register_events(image_client_handle, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)image_client_handle);

}

void doorbell_ws_start_all(void)
{
    esp_websocket_client_start(audio_client_handle);
    esp_websocket_client_start(image_client_handle);
}
void droobell_ws_stop_all(void)
{
    esp_websocket_client_stop(audio_client_handle);
    esp_websocket_client_stop(image_client_handle);
}

bool doorbell_ws_is_audio_connected(void)
{
    return esp_websocket_client_is_connected(audio_client_handle) ;
}
bool doorbell_ws_is_image_connected(void)
{
    return esp_websocket_client_is_connected(image_client_handle);
}


void doorbell_ws_send_audio(uint8_t *data_buffer,uint32_t data_size)
{
    if (doorbell_ws_is_audio_connected())
    {
        esp_websocket_client_send_bin(audio_client_handle,(char *)data_buffer,data_size,1000);
    }else
    {
        ESP_LOGI(TAG,"audio client disconect");
    }
}
void doorbell_ws_send_image(uint8_t *data_buffer,uint32_t data_size)
{
    if (doorbell_ws_is_image_connected())
    {   
        esp_websocket_client_send_bin(image_client_handle,(char *)data_buffer,data_size,1000);
    }else
    {
        ESP_LOGI(TAG,"image client disconnect");
    }
}