#include <algorithm>
#include <array>
#include <cstring>
#include "M5Chain.h"
#include "driver/gpio.h"
#include "eh_agent.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"

namespace {
constexpr gpio_num_t keys[] = {GPIO_NUM_0, GPIO_NUM_17};
struct Module { Chain *bus = nullptr; uint8_t id = 0; };
Chain buses[2];
Module matrix, buzzer;
uint16_t frame[64]{}, previous[64]{};
int goodFrames = 0, goodTones = 0;
int64_t nowMs() { return esp_timer_get_time()/1000; }
void discover(Chain &bus) {
    uint16_t count = 0;
    if (!bus.isDeviceConnected(2,100) || bus.getDeviceNum(&count,300)!=CHAIN_OK) return;
    for (uint16_t id=1; id<=std::min<int>(count,250); ++id) {
        chain_device_type_t type{};
        if (bus.getDeviceType(id,&type,100)!=CHAIN_OK) continue;
        if (type==CHAIN_BUZZER_TYPE_CODE) buzzer={&bus,(uint8_t)id};
        if (type==CHAIN_RGB_TYPE_CODE) matrix={&bus,(uint8_t)id};
    }
}
void tone(int hz, int duration) {
    uint8_t status=0;
    if (buzzer.bus && buzzer.bus->setBuzzerAutoPlay(buzzer.id,hz,30,duration,&status,35)==CHAIN_OK) ++goodTones;
}
void present() {
    if (!memcmp(previous,frame,sizeof(frame))) return;
    uint8_t status=0;
    if (matrix.bus->setRGBBufferRefresh(matrix.id,frame,&status,40)==CHAIN_OK && status==1) {
        memcpy(previous,frame,sizeof(frame)); ++goodFrames;
    }
}
struct Button {
    bool raw=false, stable=false;
    int64_t changed=0;
    bool press(gpio_num_t pin,int64_t t) {
        bool down=!gpio_get_level(pin);
        if (down!=raw) { raw=down; changed=t; }
        if (t-changed<18 || raw==stable) return false;
        stable=raw;
        return stable;
    }
};
void play() {
    enum Phase { Ready, Playing, Lost, Won };
    Phase phase=Ready;
    Button buttons[2];
    std::array<int,64> body{27,26,25};
    const int dx[]={1,0,-1,0}, dy[]={0,1,0,-1};
    int length=3, direction=0, turn=0, food=29;
    int64_t nextMove=0;
    bool reported=false;
    for (;;) {
        const int64_t t=nowMs();
        const bool left=buttons[0].press(keys[0],t);
        const bool right=buttons[1].press(keys[1],t);
        if (phase!=Playing && (left || right)) {
            body={27,26,25}; length=3; direction=0; turn=0; food=29;
            phase=Playing; nextMove=t+600;
        } else if (phase==Playing && !turn && left!=right) {
            turn=left?-1:1;
        }
        if (phase==Playing && t>=nextMove) {
            direction=(direction+4+turn)%4; turn=0;
            int x=body[0]%8+dx[direction], y=body[0]/8+dy[direction];
            int dest=y*8+x;
            bool eat=dest==food;
            auto occupiedEnd=body.begin()+length-(eat?0:1);
            if (x<0 || x>=8 || y<0 || y>=8 ||
                std::find(body.begin(),occupiedEnd,dest)!=occupiedEnd) {
                phase=Lost; tone(165,180);
            } else {
                if (eat) ++length;
                std::move_backward(body.begin(),body.begin()+length-1,body.begin()+length);
                body[0]=dest;
                if (eat) {
                    tone(784,75);
                    if (length==64) phase=Won;
                    else {
                        int pick=esp_random()%(64-length);
                        for (int cell=0;cell<64;++cell) {
                            if (std::find(body.begin(),body.begin()+length,cell)==body.begin()+length && pick--==0) {
                                food=cell; break;
                            }
                        }
                    }
                }
            }
            nextMove=t+std::max(175,475-(length-3)*12);
        }
        memset(frame,0,sizeof(frame));
        for (int i=length-1;i>=0;--i)
            frame[body[i]]=phase==Lost?0xf800:(i==0?0x07ff:0x07e0);
        if (phase!=Won && phase!=Lost) frame[food]=(t/350)%2?0xfbe0:0xf980;
        present();
        if (!reported && goodFrames && eh_connected()) {
            char detail[100];
            snprintf(detail,sizeof(detail),"{\"matrix\":%u,\"buzzer\":%u}",matrix.id,buzzer.id);
            eh_event("snake.ready",detail); reported=true;
        }
        vTaskDelay(pdMS_TO_TICKS(8));
    }
}

}
extern "C" void app_main() {
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    gpio_config_t inputs{};
    inputs.pin_bit_mask=(1ULL<<keys[0])|(1ULL<<keys[1]);
    inputs.mode=GPIO_MODE_INPUT; inputs.pull_up_en=GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&inputs));
    ESP_ERROR_CHECK(buses[0].begin(UART_NUM_2,115200,6,5));
    ESP_ERROR_CHECK(buses[1].begin(UART_NUM_1,115200,48,47));
    while (!matrix.bus) {
        for (auto &bus:buses) discover(bus);
        ESP_LOGI("snake","matrix=%u buzzer=%u",matrix.id,buzzer.id);
        if (!matrix.bus) vTaskDelay(pdMS_TO_TICKS(750));
    }
    uint8_t status=0;
    matrix.bus->setRGBMode(matrix.id,RGB_PIXEL_MODE,&status);
    matrix.bus->setRGBBrightness(matrix.id,30,&status);
    if (buzzer.bus) buzzer.bus->setBuzzerMode(buzzer.id,BUZZER_MODE_AUTO_PLAY,&status);
    play();
}
