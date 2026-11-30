#include "flame.hpp"
#include "M5Chain.h"
#include "driver/gpio.h"
#include "eh_agent.h"
#include "esp_timer.h"
#include <cstdio>

struct Module { Chain *bus=nullptr; uint8_t id=0; };
static Chain buses[2];
static Module matrix,angle,mic;
static void discover() {
    for (auto &bus:buses) {
        uint16_t n=0;
        if (bus.getDeviceNum(&n,120)!=CHAIN_OK) continue;
        for (int i=1;i<=std::min<int>(n,254);++i) {
            chain_device_type_t type{};
            if (bus.getDeviceType(i,&type,40)!=CHAIN_OK) continue;
            Module module{&bus,static_cast<uint8_t>(i)};
            if (type==CHAIN_ANGLE_TYPE_CODE) angle=module;
            if (type==CHAIN_MIC_TYPE_CODE) mic=module;
            if (type==CHAIN_RGB_TYPE_CODE && !matrix.bus) {
                uint8_t ack=0;
                if (bus.setRGBMode(i,RGB_PIXEL_MODE,&ack)==CHAIN_OK && ack &&
                    bus.setRGBBrightness(i,48,&ack)==CHAIN_OK && ack) matrix=module;
            }
        }
    }
}
extern "C" void app_main() {
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    gpio_config_t key{};
    key.pin_bit_mask=1ULL<<17; key.mode=GPIO_MODE_INPUT; key.pull_up_en=GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&key));
    ESP_ERROR_CHECK(buses[0].begin(UART_NUM_2,115200,6,5));
    ESP_ERROR_CHECK(buses[1].begin(UART_NUM_1,115200,48,47));
    Flame flame;
    uint16_t pixels[64]{}, knob=2048;
    int low=4096, high=-1, micErrors=0;
    int64_t scan=0,frame=0;
    bool announced=false;
    while (true) {
        int64_t now=esp_timer_get_time()/1000;
        flame.button(!gpio_get_level(GPIO_NUM_17),now);
        if ((!mic.bus || !matrix.bus || !angle.bus) && now>=scan) {
            discover(); scan=now+2000;
        }
        if (mic.bus) {
            uint16_t sample=0;
            if (mic.bus->getMIC12BitAdc(mic.id,&sample,20)==CHAIN_OK) {
                low=std::min(low,int(sample)); high=std::max(high,int(sample)); micErrors=0;
            } else if (++micErrors>=4) { mic={}; micErrors=0; }
        }
        if (now>=frame) {
            frame=now+50;
            if (angle.bus && angle.bus->getAngle12BitAdc(angle.id,&knob,30)!=CHAIN_OK) angle={};
            flame.listen(std::max(0,high-low));
            flame.render(pixels,knob,now);
            uint8_t ack=0;
            if (matrix.bus && (matrix.bus->setRGBBufferRefresh(matrix.id,pixels,&ack,40)!=CHAIN_OK || !ack)) matrix={};
            if (!announced && eh_connected() && matrix.bus && angle.bus && mic.bus && high>=0) {
                char status[120];
                snprintf(status,sizeof status,"{\"matrix\":%u,\"angle\":%u,\"mic\":%u,\"frame_ack\":true}",matrix.id,angle.id,mic.id);
                eh_event("candle.ready",status); announced=true;
            }
            low=4096; high=-1;
        }
        vTaskDelay(pdMS_TO_TICKS(4));
    }
}
