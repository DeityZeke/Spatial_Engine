#pragma once
#include "uplands.hpp"
#include "../../examples/observation.hpp"

// Trial adapter for one survey generation. These are public, replaceable
// stage samples. No producer may reconstruct a water inventory from them.
namespace clearing::survey {
namespace obs=spatial::examples::observation;
using Rows=std::map<obs::Version,obs::Record>;
using Water=Uplands::Crown;

inline obs::View centre(spatial::Vec p,bool colour=true) {
    return {{int(std::floor(p.x/16)),int(std::floor(p.z/16))},colour};
}

class WetSurface {
    obs::Sources source;
    Rows previous;
    obs::Version revision{};
public:
    const obs::Sources &sources() const {return source;}
    void update(const Water &water) {
        Rows next;
        if(!++revision)throw std::overflow_error("survey publication revision");
        water.visitWet([&](int k,double level){
            // Stable within this Crown recipe. Position at facet centroid.
            int v=k/2%Water::width+Water::n*(k/2/Water::width);
            auto p=(water.point(v)+water.point(v+((k&1)?Water::n:1))+water.point(v+Water::n+1))*(1./3);
            auto id=obs::Version(k)+1;
            obs::Record r{id,revision,p.x,level,p.z,1u+unsigned(Water::owner(k))};
            auto old=previous.find(id);
            if(old!=previous.end() && old->second.y==level)r=old->second;
            else source.put(r);
            next.emplace(id,r);
        });
        for(auto &[id,row]:previous)if(!next.contains(id))source.remove(id);
        previous.swap(next);
    }
};

inline Rows confirmed(const obs::Publisher &p,size_t i) {
    Rows rows;
    for(auto &page:p.pages(i))for(auto r:page)
        if(!rows.emplace(r.id,r).second)throw std::logic_error("duplicate survey sample");
    return rows;
}
}
