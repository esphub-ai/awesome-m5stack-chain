#include "diagnostics.h"

#include <cstdio>
#include "dualkey_probe.h"
#include "eh_agent.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_system.h"

namespace diagnostics {
namespace {
constexpr uint32_t snapshotMagic = 0x44494147;  // "DIAG"
constexpr uint32_t noPress = UINT32_MAX;
constexpr int64_t healthEvery = 15000;

// RTC memory keeps this across software, panic and watchdog resets. A power loss
// clears it, so a boot without a valid snapshot followed a supply interruption.
struct Snapshot {
    uint32_t magic;
    uint32_t uptimeMs;
    uint32_t lastPressMs;
    int32_t batteryMv;
    int32_t vbusMv;
    uint32_t presses;
    uint32_t failures;
    uint32_t check;
};
RTC_NOINIT_ATTR Snapshot last;

Snapshot previous;
bool hasPrevious, bootSent;
esp_reset_reason_t reason;
int64_t lastPress = -1, nextHealth;
uint32_t presses, failures;
dualkey_probe_t latest;

uint32_t checksum(const Snapshot &s) {
    const uint32_t fields[] = {s.magic, s.uptimeMs, s.lastPressMs, static_cast<uint32_t>(s.batteryMv),
                               static_cast<uint32_t>(s.vbusMv), s.presses, s.failures};
    uint32_t h = 2166136261u;
    for (uint32_t field : fields) h = (h ^ field) * 16777619u;
    return h;
}

const char *reasonName(esp_reset_reason_t r) {
    switch (r) {
    case ESP_RST_POWERON: return "power_on";
    case ESP_RST_EXT: return "external";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_INT_WDT: return "interrupt_watchdog";
    case ESP_RST_TASK_WDT: return "task_watchdog";
    case ESP_RST_WDT: return "other_watchdog";
    case ESP_RST_DEEPSLEEP: return "deep_sleep";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_SDIO: return "sdio";
    case ESP_RST_USB: return "usb";
    default: return "unknown";
    }
}

void remember(int64_t now) {
    last = {snapshotMagic, static_cast<uint32_t>(now),
            lastPress < 0 ? noPress : static_cast<uint32_t>(lastPress),
            latest.battery_mv, latest.vbus_mv, presses, failures, 0};
    last.check = checksum(last);
}

void sendBoot() {
    char before[192] = "null";
    if (hasPrevious) {
        const long sincePress = previous.lastPressMs == noPress
            ? -1L : static_cast<long>(previous.uptimeMs - previous.lastPressMs);
        std::snprintf(before, sizeof(before),
                      "{\"uptime_ms\":%lu,\"since_press_ms\":%ld,\"battery_mv\":%ld,\"vbus_mv\":%ld,"
                      "\"presses\":%lu,\"failures\":%lu}",
                      static_cast<unsigned long>(previous.uptimeMs), sincePress,
                      static_cast<long>(previous.batteryMv), static_cast<long>(previous.vbusMv),
                      static_cast<unsigned long>(previous.presses), static_cast<unsigned long>(previous.failures));
    }
    char json[448];
    std::snprintf(json, sizeof(json),
                  "{\"reset\":\"%s\",\"reset_code\":%d,\"battery_mv\":%d,\"vbus_mv\":%d,\"charge_mv\":%d,"
                  "\"switch\":[%d,%d],\"previous\":%s}",
                  reasonName(reason), static_cast<int>(reason), latest.battery_mv, latest.vbus_mv,
                  latest.charge_mv, latest.switch_1, latest.switch_2, before);
    eh_event("page_turner.boot", json);
}

void sendHealth(int64_t now) {
    char json[320];
    std::snprintf(json, sizeof(json),
                  "{\"uptime_s\":%lld,\"battery_mv\":%d,\"vbus_mv\":%d,\"charge_mv\":%d,\"switch\":[%d,%d],"
                  "\"rssi\":%d,\"tx_power\":%d,\"heap_free\":%u,\"heap_min\":%u,\"presses\":%lu,\"failures\":%lu}",
                  static_cast<long long>(now / 1000), latest.battery_mv, latest.vbus_mv, latest.charge_mv,
                  latest.switch_1, latest.switch_2, latest.rssi, latest.tx_power,
                  static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_8BIT)),
                  static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(presses), static_cast<unsigned long>(failures));
    eh_event("page_turner.health", json);
}
}

void begin() {
    reason = esp_reset_reason();
    hasPrevious = last.magic == snapshotMagic && last.check == checksum(last);
    if (hasPrevious) previous = last;
    last.magic = 0;
    dualkey_probe_begin();
    dualkey_probe_read(&latest);
}

void notePress(int64_t nowMs) {
    lastPress = nowMs;
    ++presses;
}

void noteFailure() { ++failures; }

void poll(int64_t nowMs) {
    remember(nowMs);
    if (!eh_connected()) return;
    if (!bootSent) {
        sendBoot();
        bootSent = true;
        nextHealth = nowMs + healthEvery;
    } else if (nowMs >= nextHealth) {
        dualkey_probe_read(&latest);
        sendHealth(nowMs);
        nextHealth = nowMs + healthEvery;
    }
}
}
