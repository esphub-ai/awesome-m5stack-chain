#include "dualkey_probe.h"

#include <stdbool.h>
#include "driver/gpio.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "esp_wifi.h"

// Pins and dividers from the Chain DualKey V1.5 schematic.
#define SWITCH_1_GPIO 8
#define SWITCH_2_GPIO 7
#define SAMPLES 8

typedef struct {
    int gpio;
    int scale_percent;  // Divider gain: 510k/1M on the battery, 51k/100k on VBUS.
    adc_channel_t channel;
    adc_cali_handle_t cali;
    bool ready;
} probe_input_t;

static const char *TAG = "dualkey_probe";
static adc_oneshot_unit_handle_t unit;
static probe_input_t battery = {.gpio = 10, .scale_percent = 151};
static probe_input_t vbus = {.gpio = 2, .scale_percent = 151};
static probe_input_t charge = {.gpio = 9, .scale_percent = 100};

static void prepare(probe_input_t *in)
{
    adc_unit_t unit_id;
    if (adc_oneshot_io_to_channel(in->gpio, &unit_id, &in->channel) != ESP_OK || unit_id != ADC_UNIT_1) return;
    const adc_oneshot_chan_cfg_t chan = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
    if (adc_oneshot_config_channel(unit, in->channel, &chan) != ESP_OK) return;
    const adc_cali_curve_fitting_config_t cali = {
        .unit_id = ADC_UNIT_1, .chan = in->channel, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_curve_fitting(&cali, &in->cali) != ESP_OK) in->cali = NULL;
    in->ready = true;
}

static int read_mv(const probe_input_t *in)
{
    if (!unit || !in->ready) return -1;
    int sum = 0;
    for (int i = 0; i < SAMPLES; ++i) {
        int raw;
        if (adc_oneshot_read(unit, in->channel, &raw) != ESP_OK) return -1;
        sum += raw;
    }
    const int raw = sum / SAMPLES;
    int mv;
    // Without calibration data, approximate the 12 dB range as 0-3.1 V.
    if (!in->cali || adc_cali_raw_to_voltage(in->cali, raw, &mv) != ESP_OK) mv = raw * 3100 / 4095;
    return mv * in->scale_percent / 100;
}

void dualkey_probe_begin(void)
{
    // The switch lines must stay inputs: driving them high stops the DualKey powering off.
    const gpio_config_t switches = {
        .pin_bit_mask = (1ULL << SWITCH_1_GPIO) | (1ULL << SWITCH_2_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
    };
    if (gpio_config(&switches) != ESP_OK) ESP_LOGW(TAG, "Slide switch inputs unavailable");
    const adc_oneshot_unit_init_cfg_t config = {.unit_id = ADC_UNIT_1};
    if (adc_oneshot_new_unit(&config, &unit) != ESP_OK) {
        ESP_LOGW(TAG, "ADC unavailable");
        unit = NULL;
        return;
    }
    prepare(&battery);
    prepare(&vbus);
    prepare(&charge);
}

void dualkey_probe_read(dualkey_probe_t *out)
{
    out->battery_mv = read_mv(&battery);
    out->vbus_mv = read_mv(&vbus);
    out->charge_mv = read_mv(&charge);
    out->switch_1 = gpio_get_level(SWITCH_1_GPIO);
    out->switch_2 = gpio_get_level(SWITCH_2_GPIO);
    wifi_ap_record_t ap;
    out->rssi = esp_wifi_sta_get_ap_info(&ap) == ESP_OK ? ap.rssi : 0;
    int8_t power = 0;
    out->tx_power = esp_wifi_get_max_tx_power(&power) == ESP_OK ? power : 0;
}
