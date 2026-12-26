#pragma once
#include "air_lab_enclosure.hpp"
#include "air_panels.hpp"
#include <iostream>
#include <map>

namespace enclosure {
// Read-only one-metre parent experiment. Reconstruct all eight children,
// including implicit ambient. Keep film neighbours and source parents fine.
struct StorageSurvey {
    struct Parent {
        std::array<std::array<double,8>,3> values{};
        bool pinned=false;
    };
    std::map<std::array<int,3>,Parent> parents;
    Parent &parent(Vec p) {return parents[{int(p.x),int(p.y),int(p.z)}];}
    void observe(Vec p,CombustionAir::Channel channel,double amount) {
        int i=(int(p.x*2)&1)*4+(int(p.y*2)&1)*2+(int(p.z*2)&1);
        parent(p).values[int(channel)][i]=amount;
    }
    struct Channel {
        size_t count{},weak{},saved{},exact{};
        double total{},weakAmount{},shifted{},worst{};
    };
    void report(int edge,const CombustionAir &gas,const AirPanels &panels) {
        Vec span{double(edge),double(edge),double(edge)};
        for(auto &t:panelTiles(panels,span)) {
            parent(t.low).pinned=true;
            parent(t.high).pinned=true;
        }
        for(auto &f:gas.sources()) parent(f.burner.position).pinned=true;
        // Convert 0.001 K, 1 microgram/m³ and one ppm to cell amounts.
        constexpr double units[]{150.,.125,.125},bounds[]{.001,1e-6,1e-6};
        Channel stats[3]{};
        for(auto &[key,p]:parents) for(int i=0;i<3;++i) {
            auto &s=stats[i];
            auto &v=p.values[i];
            double sum=0;
            size_t n=0;
            for(double x:v) if(x!=0) {
                sum+=x;
                ++n;
                if(std::abs(x)<=units[i]*bounds[i]) {
                    ++s.weak;
                    s.weakAmount+=std::abs(x);
                }
            }
            s.count+=n;
            s.total+=sum;
            if(p.pinned || n<2) continue;
            double delta=0,largest=0;
            for(double x:v) {
                double change=std::abs(x-sum/8);
                largest=std::max(largest,change);
                delta+=change;
            }
            if(largest>units[i]*bounds[i]) continue;
            if(!largest) s.exact+=n-1;
            s.saved+=n-1;
            s.shifted+=delta*.5;
            s.worst=std::max(s.worst,largest/units[i]);
        }
        auto inventory=gas.air().inventory();
        valid(std::abs(stats[0].total-inventory.joules)<.001 &&
              std::abs(stats[1].total-inventory.smoke)<1e-8 &&
              std::abs(stats[2].total-gas.deficit())<1e-8);
        for(auto &s:stats)
            std::cout<<','<<s.weak<<','<<s.weakAmount<<','<<s.exact<<','<<s.saved<<','<<s.shifted<<','<<s.worst;
    }
};

struct StorageWork {
    size_t advection{},mixing{},film{},fire{},indexed{},skipped{};
    double pressureUs{},transferUs{},mixUs{},publishUs{},oxygenUs{};
    void add(const CombustionAir::Work &w) {
        auto &a=w.air;
        advection+=a.advectedKeys;
        mixing+=a.mixedKeys;
        film+=a.filmKeys;
        fire+=a.sourceKeys;
        indexed+=a.indexedMix;
        skipped+=w.idle;
        pressureUs+=a.us[SharedAir::Work::projection];
        transferUs+=a.us[SharedAir::Work::transfer];
        mixUs+=a.mixUs;
        publishUs+=a.us[SharedAir::Work::publication];
        oxygenUs+=w.oxygenUs;
    }
    static void header() {
        std::cout<<",path,ticks,indexed,idle,advection_keys,mixing_keys,film_keys,source_keys,staged,published,"
                   "mix_bytes,projection_us,transfer_us,mix_us,oxygen_us,publication_us";
        for(auto name:{"heat","soot","deficit"}) for(auto field:{"weak","weak_amount","exact","saved","shifted","worst"})
            std::cout<<','<<name<<'_'<<field;
    }
    void report(bool fast,size_t n,const SharedAir::Work &a) {
        std::cout<<','<<(fast?"indexed":"reference")<<','<<n<<','<<indexed<<','<<skipped
                 <<','<<advection<<','<<mixing<<','<<film<<','<<fire<<','<<a.gasStaged<<','<<a.gasPublished
                 <<','<<a.mixBytes<<','<<pressureUs/n<<','<<transferUs/n<<','<<mixUs/n<<','<<oxygenUs/n<<','<<publishUs/n;
        *this={};
    }
};
} // namespace enclosure
