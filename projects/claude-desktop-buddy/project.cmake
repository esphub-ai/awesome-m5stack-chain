include(FetchContent)

FetchContent_Declare(esp_desktop_buddy_src
    URL https://codeload.github.com/espressif/esp-desktop-buddy/tar.gz/b6bac05db208717676e70180e5269d79f32b2d68
    URL_HASH SHA256=28f7a09c2b2c946416eb0a81296b45b8c2da381ed0da021aff52d22a0c9a7958
    PATCH_COMMAND git apply --no-index --whitespace=nowarn "${EH_PROJECT_DIR}/esphub.patch"
)
FetchContent_GetProperties(esp_desktop_buddy_src)
if(NOT esp_desktop_buddy_src_POPULATED)
    FetchContent_Populate(esp_desktop_buddy_src)
endif()

set(ESP_DESKTOP_BUDDY_SRC_DIR "${esp_desktop_buddy_src_SOURCE_DIR}" CACHE PATH "Upstream espressif/esp-desktop-buddy source directory" FORCE)
list(APPEND EXTRA_COMPONENT_DIRS
    "${ESP_DESKTOP_BUDDY_SRC_DIR}/components"
    "${ESP_DESKTOP_BUDDY_SRC_DIR}/examples/common/components"
)
