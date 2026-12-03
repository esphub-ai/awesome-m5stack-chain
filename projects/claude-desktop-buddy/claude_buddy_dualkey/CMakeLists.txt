# Build espressif/esp-desktop-buddy examples/m5_dualkey_headless from immutable upstream source.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(demo "${ESP_DESKTOP_BUDDY_SRC_DIR}/examples/m5_dualkey_headless/main")
    set(srcs
        "${demo}/app_main.c"
        "${demo}/app_commands.c"
        "${demo}/board_hw.c"
    )
    set_source_files_properties("${demo}/app_main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=claude_buddy_dualkey_main")
endif()

idf_component_register(
    SRCS ${srcs}
    PRIV_INCLUDE_DIRS "${demo}"
    PRIV_REQUIRES
        esp_desktop_buddy
        esp_desktop_buddy_transport_ble
        example_console
        example_app_helpers
        example_status
        espressif__cjson
        espressif__led_strip
        esp_adc
        esp_driver_gpio
        driver
    WHOLE_ARCHIVE
)
