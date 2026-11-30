// SPDX-License-Identifier: MIT
#include "eh_agent.h"

extern "C" void captain_demo_main();

extern "C" void app_main()
{
    // The upstream firmware owns Wi-Fi: like upstream, it only joins a network while Chain IoT
    // or the Settings Wi-Fi portal is open, using the networks saved by EspHub. Hold BtnB while
    // powering on to return to the EspHub Bootloader for OTA or Wi-Fi setup.
    ESP_ERROR_CHECK(eh_agent_start());
    captain_demo_main();
}
