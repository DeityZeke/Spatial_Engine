#pragma once
#include "spatial.hpp"

namespace clearing::shared {
// Display only. Advance a cursor in owner ticks, independent of render rate
// and of how many fixed updates the client consumed before this draw.
class EyePlayback {
    using Id=std::uint64_t;
    using Vec=spatial::Vec;
    struct Point {Id tick;Vec eye;};
    std::array<Point,8> history{};
    unsigned count{};
    Id generation{},visit{};
    double behind{};
public:
    Vec sample(Id world,Id trip,Id tick,Vec eye,double elapsedTicks,bool cut=false) {
        // A normal publication spans three ticks. Keep one extra for jitter.
        // Use differences of integer timestamps even in very old worlds.
        auto &latest=history[0];
        if(!count || generation!=world || visit!=trip || cut || tick<latest.tick ||
           tick-latest.tick>6 || elapsedTicks>6 || elapsedTicks<0) {
            generation=world;
            visit=trip;
            latest={tick,eye};
            count=1;
            behind=4;
            return eye;
        }
        auto gap=tick-latest.tick;
        if(gap) {
            count=std::min(count+1,unsigned(history.size()));
            std::move_backward(history.begin(),history.begin()+count-1,history.begin()+count);
            latest={tick,eye};
        }
        // Once the newest point is reached, wait. When a publication arrives
        // early, recover excess delay gradually instead of jumping a frame.
        behind=std::clamp(behind+double(gap)-elapsedTicks,0.,6.);
        if(behind>4.)behind-=std::min(behind-4.,elapsedTicks*.03);
        for(unsigned i=1;i<count;++i) {
            auto &a=history[i];
            auto &b=history[i-1];
            double age=double(tick-a.tick);
            if(age>=behind)
                return a.eye+(b.eye-a.eye)*((age-behind)/double(b.tick-a.tick));
        }
        return history[count-1].eye;
    }
};
} // namespace clearing::shared
