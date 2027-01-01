#pragma once
#include "forest.hpp"
#include <algorithm>
#include <bit>
#include <stdexcept>
#include <cmath>
#include <span>

namespace clearing::forest {
// Two one-dimensional projections along (-.80,.51,.317), per 16 m column.
// All points on the same sun ray have the same z+.317/.8*x and y+.51/.8*x.
// Each bit refers to one stable position in that column's reference list.
// A cut or leaf removal only shrinks support. Logs have their own directory.
struct Canopy {
    static constexpr unsigned slices=8,stride=2*slices,words=logTiles*stride;
    static std::vector<Word> build(std::span<const Word> packet) {
        constexpr double dz=.317/.8,dy=.51/.8;
        if(packet.size()<1+4*logTiles)throw std::invalid_argument("Missing regional stand");
        std::vector<Word> out(words);
        auto scalar=[&](unsigned i){return double(std::bit_cast<float>(packet[i]));};
        auto mark=[&](unsigned first,double low,double high,double width,Word bit) {
            // Pad the clipped footprint for the ray overlap and float transforms.
            auto index=[&](double value){return std::clamp(int(slices*value/width),0,int(slices)-1);};
            for(int i=index(low-.08);i<=index(high+.08);++i)out[first+i]|=bit;
        };
        for(unsigned tile=0;tile<logTiles;++tile) {
            unsigned head=1+4*tile,count=packet[head+1],start=tile*stride;
            if(!count || count>32)continue;
            double x0=16.*(tile%250)-2000,z0=16.*(tile/250)-2000;
            double low=scalar(head+2),height=scalar(head+3)-low+16*dy;
            if(packet[head]>packet.size()-count)throw std::invalid_argument("Bad column range");
            for(unsigned i=0;i<count;++i) {
                unsigned record=packet[packet[head]+i];
                if(record>packet.size()-8)throw std::invalid_argument("Bad tree record");
                auto &model=library().report.at(packet[record+6]&255u);
                double x=scalar(record),y=scalar(record+1),z=scalar(record+2),s=scalar(record+3);
                double r=s*std::sqrt(model.radius2);
                double a=std::max(0.,x-x0-r),b=std::min(16.,x-x0+r);
                double c=std::max(0.,z-z0-r),d=std::min(16.,z-z0+r);
                if(a>b+.08 || c>d+.08)continue;
                mark(start,c+dz*a,d+dz*b,16*(1+dz),1u<<i);
                // The eastern root is refitted to live grade in the shader.
                if(x>=320 && x<1856 && z>=384 && z<1920)
                    mark(start+slices,0,height,height,1u<<i);
                else
                    mark(start+slices,y-low-12*s+dy*a,y-low+(model.top-12)*s+dy*b,height,1u<<i);
            }
        }
        return out;
    }
};
}
