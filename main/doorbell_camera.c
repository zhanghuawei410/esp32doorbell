#include "doorbell_camera.h"
#define TAG  "example:take_picture"
static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
    .pin_sccb_sda = -1,
    .pin_sccb_scl = -1, //-1 表示之前已经初始化过了
    .sccb_i2c_port = 0, // 使用之前初始化过的iic

    .pin_d7 = CAM_PIN_D7,
    .pin_d6 = CAM_PIN_D6,
    .pin_d5 = CAM_PIN_D5,
    .pin_d4 = CAM_PIN_D4,
    .pin_d3 = CAM_PIN_D3,
    .pin_d2 = CAM_PIN_D2,
    .pin_d1 = CAM_PIN_D1,
    .pin_d0 = CAM_PIN_D0,
    .pin_vsync = CAM_PIN_VSYNC,
    .pin_href = CAM_PIN_HREF,
    .pin_pclk = CAM_PIN_PCLK,

    //XCLK 20MHz or 10MHz for OV2640 double FPS (Experimental)
    .xclk_freq_hz = 20000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG, //JPEG  这里不使用RGB格式，RGB格式原生图片太大会导致卡顿，先 生成JPEG格式，后使用函数转换成RGB格式
    // 补充上面，摄像头output出来的原始数据是 RGB，我们这里使用JPEG，查看OV2640也支持JPEG格式，他会通过RGB压缩成JPEG格式，output出来
    .frame_size = FRAMESIZE_QVGA,    //QQVGA-UXGA, For ESP32, do not use sizes above QVGA when not JPEG. The performance of the ESP32-S series has improved a lot, but JPEG mode always gives better frame rates.

    .jpeg_quality = 12, //0-63, for OV series camera sensors, lower number means higher quality
    .fb_count = 2,       //When jpeg mode is used, if fb_count more than one, the driver will work in continuous mode.
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

esp_err_t doorbell_camera_init(void)
{
    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK)
    {
        ESP_LOGI(TAG, "Camera Init Failed");
        return err;
    }

    return ESP_OK;
}

camera_fb_t * doorbell_camera_capture(void)
{
   camera_fb_t *pic = esp_camera_fb_get();
   return pic;

}
void doorbell_camera_jpeg2rgb565(uint8_t *jpeg_data,uint32_t jpeg_len,uint8_t *rgb565_buffer)
{
        //JPEG decode config
    esp_jpeg_image_cfg_t jpeg_cfg = {
        .indata = jpeg_data,
        .indata_size = jpeg_len,
        .outbuf = rgb565_buffer, // 解码后的图片数据保存在pixels中  进行关联
        .outbuf_size = 320 * 240 * sizeof(uint16_t),
        .out_format = JPEG_IMAGE_FORMAT_RGB565,
        .out_scale = JPEG_IMAGE_SCALE_0,
        .flags = {
            .swap_color_bytes = 1,
        }
    };

    esp_jpeg_image_output_t outimg;
    // 将照片解码成RGB565格式，保存到jpeg_cfg中的 pixels中，pixels 在上面 已经和 jpeg_cfg
    esp_jpeg_decode(&jpeg_cfg, &outimg);
}
void doorbell_camera_return_fb(camera_fb_t *pic)
{
    esp_camera_fb_return(pic);
}