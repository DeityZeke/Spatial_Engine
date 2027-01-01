#include "regions.hpp"
#include <set>

namespace spatial {
RegionIndex::RegionIndex(std::span<const RegionEntry> entries,unsigned metres) {
    if(!metres || entries.size()>UINT32_MAX/5) throw std::invalid_argument("Invalid region dimensions");
    if(entries.empty()) return;
    using Key=std::array<Cell,3>;
    std::set<uint32_t> seen;
    for(auto &e:entries) {
        if(!seen.insert(e.id).second) throw std::invalid_argument("Repeated regional identity");
        for(int a=0;a<3;++a)
            if(!(e.support.lo[a]>=-limit*pitch && e.support.hi[a]<=limit*pitch &&
                 e.support.lo[a]<=e.support.hi[a])) throw std::invalid_argument("Invalid region support");
    }
    ids.reserve(entries.size());
    auto build=[&](auto &self,std::span<const RegionEntry> parts,int level)->void {
        auto first=nodes.size();
        auto box=parts.front().support;
        for(auto &e:parts) {
            auto &b=e.support;
            box.lo={std::min(box.lo.x,b.lo.x),std::min(box.lo.y,b.lo.y),std::min(box.lo.z,b.lo.z)};
            box.hi={std::max(box.hi.x,b.hi.x),std::max(box.hi.y,b.hi.y),std::max(box.hi.z,b.hi.z)};
        }
        nodes.push_back({box,uint32_t(ids.size()),uint32_t(parts.size()),0});
        if(level<0 || parts.size()==1) {
            for(auto &e:parts) ids.push_back(e.id);
        } else {
            std::map<Key,std::vector<RegionEntry>> groups;
            double side=std::ldexp(double(metres),level);
            for(auto &e:parts) {
                auto p=(e.support.lo+e.support.hi)*.5;
                Key key{};
                for(int a=0;a<3;++a) key[a]=Cell(std::floor(p[a]/side));
                groups[key].push_back(e);
            }
            for(auto &[_,group]:groups) self(self,group,level-1);
        }
        nodes[first].escape=uint32_t(nodes.size());
    };
    build(build,entries,3);
}
} // namespace spatial
