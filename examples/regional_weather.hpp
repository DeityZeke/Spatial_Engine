#pragma once
#include "landscape.hpp"
#include "water.hpp"
#include <cmath>
#include <stdexcept>

// A one-hour regional experiment. Amounts are kg per horizontal m²
// (mm water equivalent), including the finite airborne column.
namespace spatial::examples::weather {
constexpr int pitch=64,side=formations::Landscape::edge/pitch;
constexpr double area=pitch*pitch,column=1200;
constexpr double fusion=334000,latent=spatial::WaterPool::latent;
struct Site {
    spatial::Vec point;
    double warmth,moisture;
    bool operator==(const Site &) const=default;
};
struct Stores {
    double vapour{},cloud{},snow{},ice{},film{},runoff{};
    double total() const {return vapour+cloud+snow+ice+film+runoff;}
    double phaseJ() const {return latent*vapour-fusion*(snow+ice);}
    bool valid() const {
        return vapour>=0 && cloud>=0 && snow>=0 && ice>=0 && film>=0 && runoff>=0 && total()<=1000;
    }
    bool operator==(const Stores &) const=default;
};
struct Flux {
    double rain{},snowfall{},freeze{},melt{},condense{},evaporate{},drain{},exported{};
    // Positive energy enters from the prescribed thermal boundary.
    double boundaryJ() const {return latent*(evaporate-condense)+fusion*(melt-freeze-snowfall);}
};
struct Forcing {
    double referenceC,eastFraction; // temperature at warmth 0.5, cloud fraction moved per hour
};
inline void require(bool ok) {
    if(!ok)throw std::invalid_argument("invalid regional water step");
}
inline double temperature(const Site &s,Forcing f) {return f.referenceC+16*(s.warmth-.5);}
inline double capacity(double c) {
    // Existing liquid saturation curve has no subzero support. Hold
    // its 0 C endpoint in the cold regime instead of extrapolating.
    return column*spatial::Moisture::saturation(std::max(0.,c));
}
inline Flux exchange(Stores &current,double c) {
    require(c>=-40 && c<=50 && current.valid());
    auto s=current;
    Flux f;
    double limit=capacity(c);
    f.condense=std::max(0.,s.vapour-limit);
    s.vapour-=f.condense;
    s.cloud+=f.condense;
    // The first 0.2 mm of liquid stays suspended. Excess falls
    // at up to 2 mm/h. Remaining cloud moves on the next tick.
    double falling=std::clamp(s.cloud-.2,0.,2.);
    s.cloud-=falling;
    double phaseBudget=12*std::abs(c)*3600/fusion; // 12 W/(m² K)
    if(c<0) {
        f.snowfall=falling;
        s.snow+=falling;
        f.freeze=std::min(phaseBudget,s.film);
        s.film-=f.freeze;
        s.ice+=f.freeze;
    } else {
        f.rain=falling;
        double loose=std::min(phaseBudget,s.snow);
        double dense=std::min(phaseBudget-loose,s.ice);
        s.snow-=loose;
        s.ice-=dense;
        f.melt=loose+dense;
        s.film+=falling+f.melt;
        f.evaporate=std::min(s.film,.12*std::max(0.,1-s.vapour/limit));
        s.film-=f.evaporate;
        s.vapour+=f.evaporate;
    }
    f.drain=std::max(0.,s.film-.75);
    s.film-=f.drain;
    s.runoff+=f.drain;
    require(s.valid());
    current=s;
    return f;
}
struct WeatherRegion {
    std::vector<Site> sites;
    std::vector<Stores> stores;
    // Sample at the same in-tile offset as the supplied station.
    // Top elevations include the host's committed surface edits.
    WeatherRegion(const spatial::Geology &g,spatial::Vec station,auto top) {
        using L=formations::Landscape;
        require(station.x>=L::x0 && station.x<L::x0+L::edge &&
                station.z>=L::z0 && station.z<L::z0+L::edge);
        sites.reserve(side*side);
        stores.reserve(side*side);
        for(int j=0;j<side;++j)for(int i=0;i<side;++i) {
            double x=L::x0+i*pitch+std::fmod(station.x-L::x0,pitch);
            double z=L::z0+j*pitch+std::fmod(station.z-L::z0,pitch);
            double y=top(x,z);
            auto h=g.habitat(x,z,y);
            sites.push_back({{x,y,z},h.warmth,h.moisture});
            stores.push_back({capacity(16)*(.55+.45*h.moisture)});
        }
    }
    static int plot(spatial::Vec p) {
        using L=formations::Landscape;
        require(p.x>=L::x0 && p.x<L::x0+L::edge && p.z>=L::z0 && p.z<L::z0+L::edge);
        return int((p.x-L::x0)/pitch)+side*int((p.z-L::z0)/pitch);
    }
    std::vector<Flux> hour(Forcing f) {
        require(f.eastFraction>=0 && f.eastFraction<=1 && sites.size()==side*side && stores.size()==sites.size());
        auto next=stores;
        std::vector<Flux> receipts(stores.size());
        for(size_t i=0;i<stores.size();++i) {
            require(stores[i].valid());
            double outgoing=f.eastFraction*stores[i].cloud;
            next[i].cloud-=outgoing;
            if(i%side)next[i].cloud+=f.eastFraction*stores[i-1].cloud;
            receipts[i]=exchange(next[i],temperature(sites[i],f));
            if(i%side==side-1)receipts[i].exported=outgoing;
        }
        stores.swap(next);
        return receipts;
    }
};
// Wet start, cold front, thaw. A prescribed comparison forcing.
inline Forcing front(int hour) {
    return {hour<6?7.:hour<18?-10.:18.,.35};
}
}
