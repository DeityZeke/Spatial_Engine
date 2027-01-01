#pragma once
#include "clearing.hpp"

namespace clearing {
struct SoundScene {
    float fire{}, fireGain{}, firePan{};
    float windSpeed{}, windPan{};
    bool indoors{};
    float sizzle{}, bubbles{}, panGain{}, panDirection{};
    float stream{}, impactGain{}, impactPan{};
    bool wetImpact{};
};

// Position determines air speed. Listener orientation only affects the stereo image.
inline SoundScene listen(const Walker &ear, WindSample air, double intensity, const Hearth *stove = nullptr,
                         const WaterKit *kit = nullptr, const Openings *openings = nullptr) {
    SoundScene scene;
    Vec right{std::cos(ear.yaw), 0, -std::sin(ear.yaw)};
    Vec fire = Vec{0, .86, 3.79} - ear.eye;
    double distance = length(fire);
    scene.fire = float(intensity);
    scene.firePan = float(.65 * dot(right, fire) / std::max(1., distance));
    scene.fireGain = float(std::min(1., 1.55 / std::max(.1, distance)));
    scene.indoors = air.indoors;
    if (!air.indoors)
        scene.fireGain *= .08f;
    scene.windSpeed = float(length(air.velocity));
    if (scene.windSpeed > 0)
        scene.windPan = float(-(air.indoors ? .62 : .23) * dot(right, air.velocity) / scene.windSpeed);
    if (stove && stove->water().kg) {
        Vec source = stove->waterSurface() - ear.eye;
        double range = std::max(1., length(source));
        scene.panGain = float((air.indoors ? 1.5 : .12) / range);
        scene.panDirection = float(.65 * dot(right, source) / range);
        // The wet film transfers heat in proportion to the temperature gap.
        // Reserve the brief sizzle for cooler liquid contacting superheated iron.
        double iron = stove->temperature(Hearth::plate);
        double gap = iron - stove->water().degrees();
        if (!stove->boilingRate())
            scene.sizzle = float(std::clamp((iron - WaterPool::boilingC) / 25, 0., 1.) *
                                 std::clamp((gap - 45) / 75, 0., 1.));
        scene.bubbles = float(1 - std::exp(-1500 * stove->boilingRate()));
    }
    if (kit && openings && kit->dischargeRate > 0 && openings->tap.area > 0) {
        Vec point = openings->tap.centre;
        point.y = openings->streamStop;
        for (unsigned i=0; i<kit->slots.size(); ++i)
            if (kit->slots[i] == WaterKit::tap && kit->cups[i].kg && point.y < kit->cavity(i).hi.y) {
                auto pool = kit->cups[i];
                point.y = UprightVessel{i+1,kit->cavity(i),pool}.level();
                scene.wetImpact = true;
            }
        Vec delta = point - ear.eye;
        double range = std::max(1.,length(delta));
        double drop = std::max(0.,openings->tap.centre.y-point.y);
        scene.stream = float(std::sqrt(std::min(1.,kit->dischargeRate*10)));
        scene.impactGain = float((air.indoors ? .18 : 1.65)*std::sqrt(drop/.375)/range);
        scene.impactPan = float(.7*dot(right,delta)/range);
    }
    return scene;
}
} // namespace clearing
