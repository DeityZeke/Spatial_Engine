#pragma once
#include "terrain.hpp"
#include <bit>

namespace clearing {
// Derived render data. Intervals from different launches may be disjoint.
// Publish the strongest uninterrupted run on each face. This prevents a
// resumed fall from painting over a gap left by a closed gate.
struct WaterView {
    struct Sheet {
        double low{},high{},volume{};
        unsigned lastAge{},count{};
        bool contact{};
        void include(const Flight &f) {
            if(!count)high=low=f.height();
            low=std::min(low,f.height());
            high=std::max(high,f.height());
            volume+=f.m3;
            lastAge=f.age;
            ++count;
        }
        double rate() const {return count?volume/(count*NaturalWater::dt):0.;}
        unsigned pack(double bed) const {
            if(!count)return 0;
            auto cm=[&](double y){return unsigned(std::clamp(std::round((y-bed)*100.),0.,4095.));};
            // Encode once per run, after accumulating real transferred volume.
            // A fourth-root scale preserves thin streams in the 8-bit channel.
            unsigned intensity=unsigned(std::round(255*std::sqrt(std::sqrt(std::min(1.,rate()/1.5)))));
            return cm(low)+(cm(high)<<12)+(intensity<<24);
        }
    };
    std::array<uint32_t,Terrain::waterWords> words{};
    static unsigned face(unsigned from,unsigned to,unsigned width) {
        int step=int(from)-int(to);
        return 4*to+(step==-1?0:step==1?1:step==-int(width)?2:3);
    }
    explicit WaterView(const TerrainWater &water) {
        const unsigned width=water.site().width;
        std::array<Vec,Terrain::waterWords/8> flux{};
        struct Face {Sheet run,best;};
        std::array<Face,Terrain::waterWords/2> sheets{};
        for(const auto &f:water.flights()) {
            auto &[run,best]=sheets[face(f.from,f.to,width)];
            if(run.count && run.lastAge!=f.age+1) {
                if(run.volume>=best.volume)best=run;
                run={};
            }
            run.include(f);
        }
        for(auto f:water.flows()) {
            Vec v{double(f.to%width)-f.from%width,0,double(f.to/width)-f.from/width};
            for(auto i:{f.from,f.to})flux[i]=flux[i]+v*f.m3s;
            auto &run=sheets[face(f.from,f.to,width)].run;
            // A raised landing switches to direct exchange. Show the
            // accepted overfall along the step while its lip is exposed.
            double lip=water.floor(f.from),landing=water.level(f.to);
            if((!run.count || run.lastAge) && lip>landing && landing>water.floor(f.to) &&
                water.level(f.from)>lip && f.m3s>0)
                run={landing,lip,f.m3s*NaturalWater::dt,0,1,true};
        }
        for(unsigned i=0;i<water.size();++i) {
            words[8*i]=std::bit_cast<uint32_t>(float(water.level(i)));
            words[8*i+1]=std::bit_cast<uint32_t>(float(water.floor(i)));
            words[8*i+2]=std::bit_cast<uint32_t>(float(flux[i].x));
            words[8*i+3]=std::bit_cast<uint32_t>(float(flux[i].z));
            for(unsigned k=0;k<4;++k) {
                auto &[run,best]=sheets[4*i+k];
                words[8*i+4+k]=(run.contact || run.volume>=best.volume?run:best).pack(water.floor(i));
            }
        }
    }
    unsigned curtain(unsigned from,unsigned to,unsigned width) const {
        return words[8*to+4+face(from,to,width)%4];
    }
};
} // namespace clearing
