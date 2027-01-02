#pragma once
#include "clearing.hpp"

namespace clearing::shared {
inline void studioPointer(Walker &w,double yaw,double pitch,double steps,double speed){
    w.yaw+=yaw;
    w.pitch=std::clamp(w.pitch+pitch,-1.55,1.55);
    w.eye=w.eye+w.forward()*(steps*speed*.12);
}
inline void studioTravel(Walker &w,const bool *keys,double seconds,double speed){
    double dt=std::min(seconds,.08);
    w.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*1.5*dt;
    w.pitch=std::clamp(w.pitch+(keys[VK_UP]-keys[VK_DOWN])*1.5*dt,-1.55,1.55);
    Vec right{std::cos(w.yaw),0,-std::sin(w.yaw)};
    Vec motion=w.forward()*(keys['W']-keys['S'])+right*(keys['D']-keys['A'])+
               Vec{0,double(keys['E']-keys['Q']),0};
    double rate=speed*(keys[VK_CONTROL]?.15:keys[VK_SHIFT]?3.:1.);
    w.eye=w.eye+motion*(dt*rate/std::max(1.,length(motion)));
}
}
