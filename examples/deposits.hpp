#pragma once
#include "geology_noise.hpp"
#include "spatial.hpp"

namespace formations::atlas {
using namespace spatial::geology_detail;

// Local authoring controls for layered sections. Coordinates are metres
// inside a 256 m square, centred on the origin. A gap means air.
// These labels are distinct geological facies, not simulation properties.
enum class Facies {granite, shale, sandstone, limestone, calcite, gravel, silt,
    sand, peat, soil, ice, snow, lava, ash, basalt, wood, count};
struct Layer {
    double low, high;
    Facies material;
    bool operator==(const Layer &) const = default;
};
struct Column {
    std::vector<Layer> beds;
    void add(double low,double high,Facies material) {
        if(!std::isfinite(low) || !std::isfinite(high) || low<0 || high<low ||
           (!beds.empty() && low<beds.back().high) || material>=Facies::count)
            throw std::invalid_argument("overlapping or invalid geological beds");
        if(high>low)beds.push_back({low,high,material});
    }
    double top() const {return beds.empty()?0.:beds.back().high;}
    void raise(double high,Facies material) {add(top(),high,material);}
    std::optional<Facies> at(double y) const {
        for(auto &b:beds)if(y>=b.low && y<b.high)return b.material;
        return {};
    }
};
using Sampler=Column(*)(double x,double z,unsigned seed);
}
