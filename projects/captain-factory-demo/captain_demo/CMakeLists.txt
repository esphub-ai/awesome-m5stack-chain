# Build the official M5Stack Chain Captain user demo from immutable upstream source.
# The libraries pinned by upstream repos.json are fetched at the same refs and patched with
# upstream's own patches, then compiled into this component.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    set(codeload https://codeload.github.com)

    FetchContent_Declare(captain_upstream
        URL ${codeload}/m5stack/M5Chain-Captain-UserDemo/tar.gz/d73c3b2b0201f832db9a2338b01147b0c45e0d42
        URL_HASH SHA256=5e94f40561876fc6d8dca990456b84b10839ea14855c965b6793c9565905d6be
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(captain_upstream)
    if(NOT captain_upstream_POPULATED)
        FetchContent_Populate(captain_upstream)
    endif()
    set(upstream "${captain_upstream_SOURCE_DIR}")

    FetchContent_Declare(captain_mooncake
        URL ${codeload}/Forairaaaaa/mooncake/tar.gz/refs/tags/v2.3.3
        URL_HASH SHA256=e69aeecbbdfeafc2360a6d0100494916b7dad1d98f802d872f6aadd5067f8697)
    FetchContent_Declare(captain_mooncake_log
        URL ${codeload}/Forairaaaaa/mooncake_log/tar.gz/refs/tags/v1.5.0
        URL_HASH SHA256=b1ebea6538cbca2314974bc0cdeceb8402d15f698dcbd794a1615002c91a864c)
    FetchContent_Declare(captain_smooth_ui_toolkit
        URL ${codeload}/Forairaaaaa/smooth_ui_toolkit/tar.gz/refs/tags/v2.14.0
        URL_HASH SHA256=7f141f160ff35343ffc73bc723b4bee34fe13d426fbcecacc6e2d6cdca969aab)
    FetchContent_Declare(captain_m5gfx
        URL ${codeload}/m5stack/M5GFX/tar.gz/refs/tags/0.2.28
        URL_HASH SHA256=5fcaaa11366f4f80e291564275ae4ecb1e827f28957b4224894d256c88512f1b
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${upstream}/patches/M5GFX-lvgl-font.patch")
    FetchContent_Declare(captain_arduinojson
        URL ${codeload}/bblanchon/ArduinoJson/tar.gz/refs/tags/v7.4.3
        URL_HASH SHA256=a2a8a277fc3cd0404499199bf1468682ea3688f354be0eaf6af8648366911257)
    FetchContent_Declare(captain_wifi_connect
        URL ${codeload}/78/esp-wifi-connect/tar.gz/c24b97c194e6b4a1d7be0237b3c28980661cac1e
        URL_HASH SHA256=a3fc7d2f4e33b31a56daa4ccfb5b87e69753421ad5eb07817933f788fa76c33e
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${upstream}/patches/esp-wifi-connect-thread-safety.patch")
    foreach(dep captain_mooncake captain_mooncake_log captain_smooth_ui_toolkit
                captain_m5gfx captain_arduinojson captain_wifi_connect)
        FetchContent_GetProperties(${dep})
        if(NOT ${dep}_POPULATED)
            FetchContent_Populate(${dep})
        endif()
    endforeach()

    set(demo "${upstream}/main")
    set(mooncake "${captain_mooncake_SOURCE_DIR}/src")
    set(mooncake_log "${captain_mooncake_log_SOURCE_DIR}/src")
    set(uitk "${captain_smooth_ui_toolkit_SOURCE_DIR}/src")
    set(gfx "${captain_m5gfx_SOURCE_DIR}/src")
    set(wifi_connect "${captain_wifi_connect_SOURCE_DIR}")

    # Sets CHAIN_CAPTAIN_ASSET_SOURCES (pre-generated LVGL fonts and images).
    include("${demo}/assets/assets.cmake")

    file(GLOB_RECURSE demo_sources
        "${demo}/apps/*.c" "${demo}/apps/*.cc" "${demo}/apps/*.cpp"
        "${demo}/hal/*.c" "${demo}/hal/*.cc" "${demo}/hal/*.cpp")
    file(GLOB_RECURSE library_sources
        "${mooncake}/*.c" "${mooncake}/*.cc" "${mooncake}/*.cpp"
        "${mooncake_log}/*.c" "${mooncake_log}/*.cc" "${mooncake_log}/*.cpp"
        "${uitk}/*.c" "${uitk}/*.cc" "${uitk}/*.cpp")
    # Same source set as M5GFX's own ESP-IDF component for esp32s3.
    file(GLOB gfx_sources
        "${gfx}/*.cpp"
        "${gfx}/lgfx/Fonts/efont/*.c"
        "${gfx}/lgfx/Fonts/IPA/*.c"
        "${gfx}/lgfx/utility/*.c"
        "${gfx}/lgfx/v1/*.cpp"
        "${gfx}/lgfx/v1/misc/*.cpp"
        "${gfx}/lgfx/v1/panel/*.cpp"
        "${gfx}/lgfx/v1/platforms/esp32/*.cpp"
        "${gfx}/lgfx/v1/platforms/esp32s3/*.cpp"
        "${gfx}/lgfx/v1/touch/*.cpp")
    file(GLOB wifi_connect_sources "${wifi_connect}/*.cc")

    set(sources
        "${demo}/main.cpp"
        ${demo_sources}
        ${CHAIN_CAPTAIN_ASSET_SOURCES}
        ${library_sources}
        ${gfx_sources}
        ${wifi_connect_sources})
    set_source_files_properties("${demo}/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=captain_demo_main")

    set(includes
        "${CMAKE_CURRENT_LIST_DIR}/include"
        "${demo}"
        "${mooncake}"
        "${mooncake_log}"
        "${uitk}"
        "${uitk}/lvgl"
        "${gfx}"
        "${wifi_connect}/include"
        "${captain_arduinojson_SOURCE_DIR}/src")
    set(embed_txt_files
        "${wifi_connect}/assets/wifi_configuration.html"
        "${wifi_connect}/assets/wifi_configuration_done.html")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    EMBED_TXTFILES ${embed_txt_files}
    PRIV_REQUIRES eh_agent driver efuse esp_adc esp_driver_gpio esp_driver_i2c esp_driver_i2s
        esp_driver_ledc esp_driver_rmt esp_driver_spi esp_driver_uart esp_event esp_http_client
        esp_http_server esp_lcd esp_mm esp_netif esp_partition esp_psram esp_timer esp_wifi json mqtt
        nvs_flash spi_flash
        lvgl__lvgl espressif__esp_lvgl_port espressif__esp_codec_dev espressif2022__bmi270
        m5stack__m5ioe1 m5stack__m5pm1 joltwallet__littlefs
)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    # Upstream applies this from its patched M5GFX component.
    target_compile_definitions(${COMPONENT_LIB} PRIVATE M5GFX_USE_LVGL_FONT=1)
    target_compile_options(${COMPONENT_LIB} PRIVATE
        -Wno-error=format-truncation
        -Wno-error=deprecated-declarations
        -Wno-error=unused-variable
        -Wno-error=unused-but-set-variable
        -Wno-error=unused-function
        -Wno-error=missing-field-initializers
        -Wno-error=maybe-uninitialized
        -Wno-error=sign-compare
        -Wno-error=switch)
endif()
