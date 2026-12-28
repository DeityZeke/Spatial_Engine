#pragma once
#include "local_support.hpp"
#include <numbers>

namespace spatial::examples {
// Trial 8. Placed solids and initial conditions shared by the lab and
// headless replay. Distances refer to the top face of each plate.
struct Runout {
    static constexpr double radius=.11, floor=.140625, end=1.375;
    static constexpr DomainId receiver=101, ramp=102;
    static constexpr Box rail{{-1.125,-.0625,-.1875},{0,0,.1875}};
    static constexpr Box returnRail{{-.875,-.0625,-.1875},{0,0,.1875}};
    static constexpr Vec gravity{0,-9.81,0};
    static constexpr double angle=std::numbers::pi/9;
    static Rigid launch() {return Rigid::rotation({0,0,1},-angle,{-.25,1.125,0});}
    static Rigid landing() {return Rigid::rotation({0,0,1},std::numbers::pi/6,{.25,.671875,0});}
    static std::shared_ptr<const Domains> stand() {
        std::vector<Domain> parts;
        auto add=[&](DomainId id,Rigid pose,Box slab) {
            Scene scene;
            scene.items.push_back({1,alignedBox(slab),0});
            parts.push_back({id,0,pose,std::make_shared<const Obstacles>(scene)});
        };
        add(100,{},{{-1.4375,floor-.0625,-.25},{1.4375,floor,.25}});
        add(receiver,landing(),returnRail);
        add(ramp,launch(),rail);
        add(103,{},{{-end-.0625,floor,-.25},{-end,floor+.3125,.25}});
        add(104,{},{{end,floor,-.25},{end+.0625,floor+.3125,.25}});
        return Domains::paged(1,parts);
    }
    static mechanics::Body3 ball(DomainId id,Vec p) {
        return {id,1,mechanics::Solid::ball,{radius,0,0},
                .75/(std::numbers::pi*radius*radius*radius),{p}};
    }
    static std::vector<mechanics::Body3> balls(unsigned cm) {
        records::valid(cm>=10 && cm<=105);
        return {ball(1,launch().point({-.01*cm,radius,0})),
                ball(2,{-1.06,floor+radius,0}),ball(3,{1.06,floor+radius,0})};
    }
};
} // namespace spatial::examples
