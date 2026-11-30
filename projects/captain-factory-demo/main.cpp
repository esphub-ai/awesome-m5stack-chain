// SPDX-License-Identifier: MIT
#include "eh_agent.h"

extern "C" void captain_demo_main();

extern "C" void app_main()
{
    // The upstream firmware owns Wi-Fi (station + configuration portal) and imports the
    // networks saved by EspHub at start-up, so the SDK does not manage Wi-Fi here.
    ESP_ERROR_CHECK(eh_agent_start());
    captain_demo_main();
}
