#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Supply, slide switch and Wi-Fi link readings on Chain DualKey.
typedef struct {
    int battery_mv;  // Battery terminal voltage, or -1 when unavailable.
    int vbus_mv;     // USB supply; readings clip near 4.7 V. -1 when unavailable.
    int charge_mv;   // TP4057 status ladder: about 3300 idle, 1650 charging, 2200 full.
    int switch_1;    // Slide switch input on GPIO8.
    int switch_2;    // Slide switch input on GPIO7.
    int rssi;        // dBm of the joined access point, or 0 when not associated.
    int tx_power;    // Wi-Fi transmit power ceiling in 0.25 dBm steps, or 0 before Wi-Fi starts.
} dualkey_probe_t;

void dualkey_probe_begin(void);
void dualkey_probe_read(dualkey_probe_t *out);

#ifdef __cplusplus
}
#endif
