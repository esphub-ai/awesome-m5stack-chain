#include <cstdio>
#include <cstring>
#include "diagnostics.h"
#include "driver/gpio.h"
#include "eh_agent.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "lwip/sockets.h"
#include <unistd.h>

namespace {
constexpr char tag[] = "page_turner";
// KEY1 (GPIO0) turns back and KEY2 (GPIO17) turns forward.
constexpr gpio_num_t keys[] = {GPIO_NUM_0, GPIO_NUM_17};
constexpr gpio_num_t ledData = GPIO_NUM_21, ledPower = GPIO_NUM_40;
// The sdcard-reader protocol: "EHPT", version, command, sequence (LE16).
// Answers add one status byte: 0 nothing to turn, 1 turned, 2 hello reply,
// 3 accepted. A page command is answered 3 once queued, then 1 or 0 when done.
constexpr uint16_t readerPort = 47391, localPort = 47392;
constexpr uint8_t version = 1;
constexpr int acceptedStatus = 3;
// Broadcasts are not acknowledged by Wi-Fi, so repeat until the reader answers.
constexpr int64_t resendAt[] = {0, 80, 250, 600};
constexpr int64_t answerTimeout = 1500;
// Turning back after a resume or a rotation rebuilds earlier pages from the start
// of the book, which can take several seconds in a long file.
constexpr int64_t resultTimeout = 30000;
constexpr int64_t searchFor = 20000, searchEvery = 2000;

struct Rgb { uint8_t r, g, b; };
constexpr Rgb off{0, 0, 0}, sending{0, 0, 24}, turned{0, 32, 0}, edge{32, 16, 0}, failed{40, 0, 0};

led_strip_handle_t leds;
int sock = -1;
uint16_t sequence;

int64_t nowMs() { return esp_timer_get_time() / 1000; }

void light(Rgb color) {
    if (!leds) return;
    for (int i = 0; i < 2; ++i) led_strip_set_pixel(leds, i, color.r, color.g, color.b);
    led_strip_refresh(leds);
}

void startLeds() {
    // The WS2812 supply switch is active low.
    gpio_config_t power{};
    power.pin_bit_mask = 1ULL << ledPower;
    power.mode = GPIO_MODE_OUTPUT_OD;
    ESP_ERROR_CHECK(gpio_config(&power));
    gpio_set_level(ledPower, 0);
    led_strip_config_t strip{};
    strip.strip_gpio_num = ledData;
    strip.max_leds = 2;
    strip.led_pixel_format = LED_PIXEL_FORMAT_GRB;
    strip.led_model = LED_MODEL_WS2812;
    led_strip_rmt_config_t rmt{};
    rmt.clk_src = RMT_CLK_SRC_DEFAULT;
    rmt.resolution_hz = 10 * 1000 * 1000;
    if (led_strip_new_rmt_device(&strip, &rmt, &leds) != ESP_OK) {
        ESP_LOGW(tag, "Key lights unavailable");
        leds = nullptr;
    }
    light(off);
}

bool openSocket() {
    if (sock >= 0) return true;
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) return false;
    int on = 1;
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(localPort);
    if (setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on)) != 0 ||
        bind(sock, reinterpret_cast<sockaddr *>(&local), sizeof(local)) != 0) {
        close(sock);
        sock = -1;
        return false;
    }
    return true;
}

void send(uint8_t command, uint16_t id) {
    if (!openSocket()) return;
    const uint8_t packet[8] = {'E', 'H', 'P', 'T', version, command,
                               static_cast<uint8_t>(id & 0xff), static_cast<uint8_t>(id >> 8)};
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(readerPort);
    to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    sendto(sock, packet, sizeof(packet), 0, reinterpret_cast<sockaddr *>(&to), sizeof(to));
}

struct Answer {
    uint16_t id;
    int status = -1;
    uint32_t from;
};
Answer answers[8];
size_t nextAnswer;

// Drain reader answers once per loop so hello and page requests never consume
// each other's replies.
void collect() {
    if (sock < 0) return;
    uint8_t packet[16];
    sockaddr_in source{};
    socklen_t length = sizeof(source);
    int size;
    while ((size = recvfrom(sock, packet, sizeof(packet), MSG_DONTWAIT,
                            reinterpret_cast<sockaddr *>(&source), &length)) > 0) {
        length = sizeof(source);
        if (size < 9 || std::memcmp(packet, "EHPT", 4) || packet[4] != version || packet[5] != 'A')
            continue;
        answers[nextAnswer] = {static_cast<uint16_t>(packet[6] | (packet[7] << 8)), packet[8],
                               source.sin_addr.s_addr};
        nextAnswer = (nextAnswer + 1) % (sizeof(answers) / sizeof(answers[0]));
    }
}

// Return the status answered for request `id`, or -1 if none has arrived. A final
// result outranks the accepted notice for the same request.
int answer(uint16_t id, uint32_t *from = nullptr) {
    int status = -1;
    for (const auto &entry : answers) {
        if (entry.status < 0 || entry.id != id) continue;
        if (from) *from = entry.from;
        if (entry.status != acceptedStatus) return entry.status;
        status = entry.status;
    }
    return status;
}

struct Key {
    bool raw = false, stable = false;
    int64_t changed = 0;
    bool pressed(gpio_num_t pin, int64_t t) {
        const bool down = !gpio_get_level(pin);
        if (down != raw) { raw = down; changed = t; }
        if (t - changed < 18 || raw == stable) return false;
        stable = raw;
        return stable;
    }
};

struct Request {
    bool active = false;
    uint16_t id = 0;
    uint8_t command = 0;
    int64_t started = 0;
    size_t sent = 0;
    bool accepted = false;
};
}

extern "C" void app_main() {
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    gpio_config_t inputs{};
    inputs.pin_bit_mask = (1ULL << keys[0]) | (1ULL << keys[1]);
    inputs.mode = GPIO_MODE_INPUT;
    inputs.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&inputs));
    startLeds();
    diagnostics::begin();

    Key buttons[2];
    // Up to four presses wait while one request is in flight.
    uint8_t queue[4];
    size_t queued = 0;
    Request request;
    int64_t lightsOut = 0, nextHello = 0, searchStart = -1;
    uint16_t helloId = 0;
    bool searching = true;

    for (;;) {
        const int64_t t = nowMs();
        collect();
        for (int i = 0; i < 2; ++i) {
            if (!buttons[i].pressed(keys[i], t)) continue;
            diagnostics::notePress(t);
            if (queued < sizeof(queue)) queue[queued++] = i ? 'N' : 'P';
        }

        if (searching && eh_connected()) {
            if (searchStart < 0) searchStart = t;
            uint32_t reader = 0;
            if (helloId && answer(helloId, &reader) == 2) {
                const auto *ip = reinterpret_cast<const uint8_t *>(&reader);
                char detail[48];
                std::snprintf(detail, sizeof(detail), "{\"reader\":\"%u.%u.%u.%u\"}", ip[0], ip[1], ip[2], ip[3]);
                ESP_LOGI(tag, "Reader found at %u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
                eh_event("page_turner.reader", detail);
                searching = false;
                for (int blink = 0; blink < 2; ++blink) {
                    light(turned); vTaskDelay(pdMS_TO_TICKS(150));
                    light(off); vTaskDelay(pdMS_TO_TICKS(150));
                }
            } else if (t - searchStart >= searchFor) {
                ESP_LOGW(tag, "No reader answered on UDP %u", readerPort);
                eh_event("page_turner.missing", "{}");
                searching = false;
                light(failed);
                lightsOut = t + 400;
            } else if (t >= nextHello) {
                helloId = ++sequence;
                send('H', helloId);
                nextHello = t + searchEvery;
            }
        }

        if (!request.active && queued) {
            request = {true, ++sequence, queue[0], t, 0};
            std::memmove(queue, queue + 1, --queued);
            light(sending);
        }
        if (request.active) {
            const size_t schedule = sizeof(resendAt) / sizeof(resendAt[0]);
            if (!request.accepted && request.sent < schedule &&
                t - request.started >= resendAt[request.sent]) {
                send(request.command, request.id);
                ++request.sent;
            }
            const int status = answer(request.id);
            if (status == acceptedStatus) request.accepted = true;
            if (status == 1 || status == 0) {
                light(status ? turned : edge);
                lightsOut = t + (status ? 150 : 300);
                request.active = false;
            } else if (t - request.started >= (request.accepted ? resultTimeout : answerTimeout)) {
                ESP_LOGW(tag, "No answer for %s page", request.command == 'N' ? "next" : "previous");
                diagnostics::noteFailure();
                light(failed);
                lightsOut = t + 400;
                request.active = false;
            }
        }
        if (lightsOut && t >= lightsOut && !request.active) {
            light(off);
            lightsOut = 0;
        }
        diagnostics::poll(t);
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
