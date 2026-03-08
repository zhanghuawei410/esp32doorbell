idf_component_register(SRCS 
                    "main.c"
                    "doorbell_button.c"
                    "doorbell_ws2812.c"
                    "doorbell_codec.c"
                    "doorbell_wifi.c"
                    "doorbell_lcd.c"
                    "doorbell_camera.c"
                    "doorbell_mqtt.c"
                    "doorbell_websocket.c"
                    INCLUDE_DIRS "."
                    EMBED_FILES "dingdong.pcm"
                    EMBED_FILES image.jpg
)
