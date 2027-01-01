#include "rigid_body.hpp"

namespace spatial::mechanics {
namespace {
void contained(std::span<const Body3> bodies,Box region) {
    for(auto &b:bodies)
        for(int a=0;a<3;++a)
            if(!(b.pose.origin[a]-b.size.x>=region.lo[a]-1e-9 &&
                 b.pose.origin[a]+b.size.x<=region.hi[a]+1e-9))
                throw std::invalid_argument("sphere left qualified support region");
}
// A finite rectangular slab can act as one fixed plane if its face
// covers the complete working cross section and all centres share a
// side. A partial face, corner or arbitrary triangle needs more evidence.
BallPlane face(Box solid,Box region,std::span<const Body3> bodies) {
    constexpr Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
    int normal=-1;
    for(int a=0;a<3;++a) {
        if(solid.lo[a]>=solid.hi[a]) throw std::invalid_argument("degenerate support");
        if(solid.lo[a]<=region.lo[a] && solid.hi[a]>=region.hi[a]) continue;
        if(normal!=-1) throw std::invalid_argument("partial support");
        normal=a;
    }
    if(normal==-1) throw std::invalid_argument("occupied working region");
    bool above=bodies.front().pose.origin[normal]>=solid.hi[normal];
    for(auto &b:bodies)
        if(above?b.pose.origin[normal]<solid.hi[normal]:b.pose.origin[normal]>solid.lo[normal])
            throw std::invalid_argument("ambiguous support side");
    return above?BallPlane{axes[normal],solid.hi[normal]}:
                 BallPlane{axes[normal]*(-1),-solid.lo[normal]};
}
}
SupportStep settleRegion(std::span<Body3> bodies,double dt,Vec gravity,const Domains &fixed,
                         Box region,BallRest *cache) {
    if(bodies.empty()) throw std::invalid_argument("empty support group");
    auto candidates=fixed.candidates(region,256);
    if(!candidates) throw std::invalid_argument("incomplete support geometry");
    contained(bodies,region);
    std::vector<BallPlane> planes;
    std::sort(candidates->begin(),candidates->end(),[](auto &a,auto &b){
        return std::pair{a.domain,a.local.id}<std::pair{b.domain,b.local.id};
    });
    for(auto &[id,item]:*candidates) {
        const auto &pose=fixed.world(id);
        if(pose.x!=Vec{1,0,0} || pose.y!=Vec{0,1,0} || pose.z!=Vec{0,0,1} ||
           std::holds_alternative<Triangle>(item.shape))
            throw std::invalid_argument("support needs translated box geometry");
        if(std::any_of(bodies.begin(),bodies.end(),[&](auto &b){return b.id==id;}))
            throw std::invalid_argument("moving participant also present as support");
        Box box=item.bounds();
        box={pose.point(box.lo),pose.point(box.hi)};
        if(overlaps(box,region)) planes.push_back(face(box,region,bodies));
    }
    // Keep both the bodies and any reusable receipt private until the
    // drift has been shown to stay inside the queried envelope.
    std::vector<Body3> trial(bodies.begin(),bodies.end());
    BallRest rest;
    if(cache) rest=*cache;
    auto result=settleBalls(trial,dt,gravity,planes,cache?&rest:nullptr);
    contained(trial,region);
    std::copy(trial.begin(),trial.end(),bodies.begin());
    if(cache) *cache=std::move(rest);
    return result;
}
} // namespace spatial::mechanics
