#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

struct Flame {
    bool lit=false, raw=false, stable=false;
    int64_t changed=0;
    float gust=0;
    void button(bool down,int64_t ms) {
        if (down!=raw) { raw=down; changed=ms; }
        if (raw==stable || ms-changed<25) return;
        stable=raw;
        if (stable) lit=!lit;
    }
    void listen(int span) {
        const float target=std::clamp((span-24)/800.f,0.f,1.f);
        gust=std::max(target,gust*.84f);
    }
    void render(uint16_t (&pixels)[64],int angle,int64_t ms) const {
        std::memset(pixels,0,sizeof pixels);
        if (!lit) return;
        const float t=(ms%600000)*.001f;
        const int height=3+std::clamp(angle,0,4095)*5/4095;
        float sway=.20f*std::sin(t*3.2f)+gust*(1.65f*std::sin(t*7.3f)+.7f*std::sin(t*11.7f));
        for (int row=0;row<height;++row) {
            float u=float(row)/(height-1);
            float center=3.5f+sway*u*u;
            float width=.68f+(1-u)*(.68f+height*.09f)+.30f*std::sin(u*3.14f);
            for (int x=0;x<8;++x) {
                float heat=std::clamp(1.f-std::abs(x-center)/width,0.f,1.f);
                if (heat<=0.f) continue;
                int red=12+int(19*heat);
                int green=int(53*heat*heat*(1.f-.60f*u));
                int blue=int(9*heat*heat*(1.f-u));
                pixels[x*8+row]=(red<<11)|(green<<5)|blue;
            }
        }
    }
};
