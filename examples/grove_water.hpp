#pragma once
#include "regional_weather.hpp"
#include <numbers>

// S-25. One 64 m plot. All water stores use kg/m² of the receiving plot.
namespace spatial::examples::grove {
struct Canopy {
    unsigned trees{};
    double projected{},fertile{};
    void add(double scale,Rock soil) {
        // Approximate a crown by a circle with radius 32 model cells.
        double radius=32*scale;
        projected+=std::numbers::pi*radius*radius;
        fertile+=soil==Rock::soil?1.:soil==Rock::clay?.7:.3;
        ++trees;
    }
    double cover() const {return 1-std::exp(-projected/weather::area);}
};
enum class Biome {cold,dry,open,woodland};
constexpr const char *names[]={"cold heath","dry scrub","open ground","woodland"};
struct Day {
    double celsius,vapour,wind,irrigation;
};
struct Response {
    double delivered{},evaporated{},transpired{};
    double wind{},dragPa{},gain{},loss{};
};
struct Plot {
    double fertility{},capacity{},soil{},tank{},cover{};
    bool seeds{};
    double meanCover{},meanWet{},meanC{};
    bool operator==(const Plot &) const=default;
    static Plot start(Canopy crown,double local,double reserve,double initialC) {
        weather::require(crown.trees && local>=0 && reserve>=0);
        double fertility=crown.fertile/crown.trees;
        // A shallow 10 cm root layer holds 12 to 24 mm of available water.
        double capacity=12+12*fertility;
        double soil=std::min(local,capacity);
        return {fertility,capacity,soil,reserve+(local-soil),crown.cover(),true,
                crown.cover(),soil/capacity,initialC};
    }
    Biome biome() const {
        if(meanC<5)return Biome::cold;
        if(meanWet<.12)return Biome::dry;
        if(meanCover>=.35)return Biome::woodland;
        return Biome::open;
    }
    Response day(Day input) {
        auto [c,v,u,requested]=input;
        weather::require(c>=0 && c<=45 && v>=0 && v<=100 && u>=0 && u<=30 &&
                         requested>=0 && requested<=100 && soil>=0 && soil<=capacity && tank>=0 &&
                         capacity>0 && cover>=0 && cover<=1 && fertility>=0 && fertility<=1);
        Response f;
        f.delivered=std::min({tank,requested,capacity-soil});
        // Balance available dynamic pressure against a quadratic loss.
        f.wind=u/std::sqrt(1+3*cover);
        f.dragPa=.5*1.2*3*cover*f.wind*f.wind;
        double deficit=std::clamp(1-v/weather::capacity(c),0.,1.);
        double water=std::min(capacity,soil+f.delivered);
        double light=1-.8*cover;
        double warmth=std::clamp((c-3)/10,0.,1.)*std::clamp((35-c)/10,0.,1.);
        double available=std::clamp((water/capacity-.08)/.40,0.,1.);
        double suitability=warmth*available*fertility;
        // Demand in mm/day. A viable seed bank permits recruitment into
        // a gap, but shares the same water, light and temperature limits.
        f.evaporated=std::min(water,(.4+.45*f.wind)*deficit*light);
        f.transpired=std::min(water-f.evaporated,.65*cover*deficit*warmth*available);
        f.gain=.1*(1-cover)*(cover+(seeds?.24*light:0))*suitability;
        f.loss=.025*cover*(1-available);
        soil=water-f.evaporated-f.transpired;
        tank-=f.delivered;
        cover=cover+f.gain-f.loss;
        meanWet+=(soil/capacity-meanWet)/10;
        meanCover+=(cover-meanCover)/10;
        meanC+=(c-meanC)/10;
        return f;
    }
};
}
