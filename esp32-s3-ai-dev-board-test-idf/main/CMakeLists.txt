idf_component_register(
    SRCS
        "app_main.cpp"
        "audio_loopback.cpp"
        "motor_driver.cpp"
        "servo_driver.cpp"
        "wifi_ap.cpp"
        "usb_camera.cpp"
        "web_server.cpp"
        "led_driver.cpp"
        "led_strip_encoder.c"
    INCLUDE_DIRS "."
    REQUIRES
        nvs_flash
        esp_wifi
        esp_event
        esp_netif
        esp_http_server
        espressif__cjson
        usb
        espressif__usb_host_uvc
        esp_driver_gpio
        esp_driver_i2s
        esp_driver_ledc
        esp_driver_mcpwm
        esp_driver_rmt
        esp_psram
        esp_timer
    EMBED_FILES
        "${CMAKE_CURRENT_LIST_DIR}/../assets/test.wav"
)

target_compile_options(${COMPONENT_LIB} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>)
