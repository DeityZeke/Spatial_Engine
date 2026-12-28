#pragma once
#include "activation.hpp"

namespace spatial::examples::activity {
using mechanics::MaterialActivity;
using mechanics::MovingMaterial;
constexpr DomainId deck=1000001;
constexpr double height=.75;
inline double x(unsigned i) {return 4.*i-2.;}

inline std::vector<MovingMaterial> stock(unsigned n) {
    std::vector<MovingMaterial> result;
    result.reserve(n);
    for(unsigned i=0;i<n;++i) {
        MaterialAssembly beam(SolidGeometry::grid,1+i,{{x(i),height,0}},
                              {{{{-.625,0,-.125},{.5625,.1875,.125}},600,1700,.13,12},
                               {{{.5625,0,-.125},{.625,.1875,.125}},7850,450,80,12}},0);
        result.emplace_back(std::move(beam),Vec{},0);
    }
    return result;
}

struct Stand {
    std::shared_ptr<const Domains> fixed;
    Journal log;
    static std::shared_ptr<const Obstacles> plate(Box b) {
        Scene s;
        s.items.push_back({1,alignedBox(b),0});
        return std::make_shared<const Obstacles>(s);
    }
    explicit Stand(unsigned n,unsigned group=1) {
        records::valid(group && n && n<=100000 && n%group==0);
        auto board=plate({{-1.5,height-.0625,-1.5},{x(group-1)-x(0)+1.5,height,1.5}});
        std::vector<Domain> all{{deck-1,0,{},plate({{x(0)-5,-.25,-4},{x(n)+5,0,4}})}};
        for(unsigned i=0;i<n/group;++i)
            all.push_back({deck+i,0,{{x(i*group),0,0}},board});
        fixed=Domains::paged(1,all);
    }
    static Support bounds(const Domain &d) {return {*d.geometry->bounds(),d.local};}
    void edit(std::span<const Domain> moves,std::span<const DomainId> remove={},Channel kind=Channel::pose) {
        std::vector<Change> delta;
        for(auto &d:moves) delta.push_back({d.id,kind,bounds(fixed->get(d.id)),bounds(d)});
        for(auto id:remove) delta.push_back({id,Channel::geometry,bounds(fixed->get(id)),{}});
        auto next=fixed->updated(log.revision(),moves,remove);
        log=log.stage(log.revision(),1,std::move(delta));
        fixed=std::move(next);
    }
    void shift(unsigned i,double dx) {
        Domain moved=fixed->get(deck+i);
        moved.local.origin.x+=dx;
        edit({&moved,1});
    }
    void drop(unsigned count) {
        std::vector<DomainId> gone;
        for(unsigned i=0;i<count;++i) gone.push_back(deck+i);
        edit({},gone);
    }
};
} // namespace spatial::examples::activity
