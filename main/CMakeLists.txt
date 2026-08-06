# Standalone gotchi firmware main component.
# Sources: gotchi core + app + slimmed HAL + stackchan avatar + vendored xiaozhi bits.

file(GLOB_RECURSE GOTCHI_SOURCES
    "main.cpp"
    "gotchi/*.cpp"
    "apps/app_gotchi/*.cpp"
    "apps/common/*.cpp"
    "stackchan/*.cpp"
    "stackchan/*/*.cpp"
    "stackchan/*/*/*.cpp"
    "stackchan/*/*/*/*.cpp"
    "stackchan/*.c"
    "stackchan/*/*.c"
    "stackchan/*/*/*.c"
    "stackchan/*/*/*/*.c"
    "hal/*.cpp"
    "hal/board/*.cc"
    "hal/board/*.cpp"
    "hal/drivers/*/*.cpp"
    "hal/drivers/*/*/*.cpp"
    "assets/*.cpp"
    "assets/*.c"
    "third_party/*.cpp"
    "third_party/*.cc"
    "third_party/xiaozhi_board/*.cc"
)

set(GOTCHI_INCLUDE_DIRS
    "."
    "gotchi"
    "apps"
    "apps/common"
    "apps/app_gotchi"
    "stackchan"
    "hal"
    "hal/board"
    "assets"
    "third_party"
    "third_party/xiaozhi_board"
)

file(GLOB EMBEDDED_ASSETS "assets/embedded/*.bin")

idf_component_register(
    SRCS ${GOTCHI_SOURCES}
    EMBED_FILES ${EMBEDDED_ASSETS}
    INCLUDE_DIRS ${GOTCHI_INCLUDE_DIRS}
    WHOLE_ARCHIVE
    PRIV_REQUIRES
        esp_pm
        esp_psram
        esp_netif
        esp_wifi
        esp_driver_gpio
        esp_driver_uart
        esp_driver_spi
        esp_driver_i2c
        esp_lcd
        esp_timer
        esp_event
        esp_http_server
        esp_http_client
        nvs_flash
        spi_flash
        fatfs
        spiffs
        wear_levelling
        efuse
        bt
        mbedtls
        json
        lvgl
        esp_lvgl_port
        ArduinoJson
        mooncake
        mooncake_log
        smooth_ui_toolkit
)
