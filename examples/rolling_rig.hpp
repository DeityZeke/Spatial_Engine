#pragma once
#include "runout.hpp"

namespace spatial::examples {
// Trial 9. Two isolated test articles share the same placed stand. The
// upper one is the normal-only control, the lower one changes surface law.
// Both see the same initial conditions and run for one physical second.
struct RollingRig {
    static constexpr double radius=Runout::radius, start=-1.125;
    static constexpr unsigned hz=240;
    static constexpr mechanics::ContactLaw laws[]={{0,.45,.32},{0,.04,.03},{}};
    static constexpr double spin[]={0,0,10,-19}; // rad/s about world +Z
    static constexpr const char *launch[]={"Rest","Push","Backspin","Topspin"};
    static constexpr const char *surface[]={"Grip","Slick","Free"};
    static std::shared_ptr<const Domains> stand() {
        Scene rail;
        rail.items.push_back({1,alignedBox({{-1.375,-.0625,-.1875},{1.375,0,.1875}}),0});
        auto slab=std::make_shared<const Obstacles>(rail);
        std::array<Domain,2> parts;
        for(unsigned i=0;i<2;++i)
            parts[i]={100+i,0,Rigid::rotation({0,0,1},-std::numbers::pi/15,{0,1.08-.58*i,0}),slab};
        return Domains::paged(1,parts);
    }
    static mechanics::Body3 ball(const Domains &fixed,unsigned i,unsigned preset) {
        records::valid(i<2 && preset<std::size(spin));
        auto pose=fixed.world(100+i);
        auto b=Runout::ball(1+i,pose.point({start,radius,0}));
        if(preset) b.velocity=pose.x*.7;
        b.spinMomentum.z=b.principal().z*spin[preset];
        return b;
    }
    static double slip(const Rigid &plane,const mechanics::Body3 &b) {
        return dot(b.velocityAt(plane.y*(-radius)),plane.x);
    }
};
} // namespace spatial::examples
