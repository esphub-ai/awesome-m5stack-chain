# Build the official M5Stack Chain DualKey firmware from immutable upstream source.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(dualkey_demo
        URL https://codeload.github.com/m5stack/M5DualKey-UserDemo/tar.gz/6f8e3cca24f2537b3dc5252df8064db9fd9a3264
        URL_HASH SHA256=89396105091636b46c7fd5c1fd857307717c85d4c293cc7d73d6f49910c6e8b4
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(dualkey_demo)
    if(NOT dualkey_demo_POPULATED)
        FetchContent_Populate(dualkey_demo)
    endif()

    set(demo "${dualkey_demo_SOURCE_DIR}/main")
    set(comps "${dualkey_demo_SOURCE_DIR}/components")

    file(GLOB_RECURSE ble_sources "${demo}/ble/*.c")
    file(GLOB_RECURSE usb_sources "${demo}/usb/*.c")
    file(GLOB_RECURSE chain_bus_sources "${demo}/chain_bus/*.cpp")
    file(GLOB_RECURSE web_img_files "${demo}/web/*.jpg" "${demo}/web/*.png")
    file(GLOB kbd_btn_sources "${comps}/keyboard_button/*.c" "${comps}/keyboard_button/src/*.c")
    file(GLOB_RECURSE m5chain_sources "${comps}/m5chain/src/*.cpp" "${comps}/m5chain/src/*.c")

    set(sources
        "${demo}/main.cpp"
        "${demo}/btn_progress.c"
        "${demo}/settings.c"
        "${demo}/dual_button.c"
        "${demo}/adc_detect.c"
        "${demo}/web/web_assets.c"
        ${ble_sources}
        ${usb_sources}
        ${chain_bus_sources}
        "${comps}/esp_duo/esp_duo.c"
        ${kbd_btn_sources}
        ${m5chain_sources}
    )

    set_source_files_properties("${demo}/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=factory_demo_main")

    set(public_includes
        "${demo}/usb"
    )
    set(priv_includes
        "${demo}/include"
        "${demo}/web"
        "${demo}/ble"
        "${demo}/chain_bus"
        "${comps}/esp_duo/include"
        "${comps}/keyboard_button/include"
        "${comps}/m5chain/src"
        "${comps}/m5chain/src/Chain"
        "${comps}/m5chain/src/ChainAngle"
        "${comps}/m5chain/src/ChainBuzzer"
        "${comps}/m5chain/src/ChainCommon"
        "${comps}/m5chain/src/ChainDLight"
        "${comps}/m5chain/src/ChainENV"
        "${comps}/m5chain/src/ChainEncoder"
        "${comps}/m5chain/src/ChainIMU"
        "${comps}/m5chain/src/ChainJoystick"
        "${comps}/m5chain/src/ChainKey"
        "${comps}/m5chain/src/ChainMIC"
        "${comps}/m5chain/src/ChainMono"
        "${comps}/m5chain/src/ChainRGB"
        "${comps}/m5chain/src/ChainPIR"
        "${comps}/m5chain/src/ChainSwitch"
        "${comps}/m5chain/src/ChainToF"
        "${comps}/m5chain/src/ChainPedal"
        "${comps}/m5chain/src/Unit8Servos2Chain"
        "${comps}/m5chain/src/UnitChainBus"
    )
    set(embed_files
        "${demo}/web/index.html"
        "${demo}/web/styles.css"
        "${demo}/web/script.js"
        "${demo}/web/favicon.ico"
        ${web_img_files}
    )
endif()

idf_component_register(
    SRCS ${sources}
    INCLUDE_DIRS ${public_includes}
    PRIV_INCLUDE_DIRS ${priv_includes}
    EMBED_FILES ${embed_files}
    PRIV_REQUIRES eh_agent driver esp_adc esp_wifi esp_netif esp_event esp_http_server
        esp_timer esp_pm esp_hid bt usb nvs_flash json lwip freertos
        espressif__tinyusb espressif__button espressif__led_strip espressif__led_indicator
        lijunru-hub__keyboard_rgb_matrix
)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        KEYBOARD_BUTTON_VER_MAJOR=1
        KEYBOARD_BUTTON_VER_MINOR=0
        KEYBOARD_BUTTON_VER_PATCH=0
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-const-variable)
    idf_component_get_property(tusb_lib espressif__tinyusb COMPONENT_LIB)
    cmake_policy(SET CMP0079 NEW)
    target_link_libraries(${tusb_lib} PRIVATE ${COMPONENT_LIB})
endif()
