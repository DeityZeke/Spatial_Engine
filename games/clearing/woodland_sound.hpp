#pragma once
#include "clearing.hpp"
#include "fire_sound.hpp"
#include <array>
#include <span>

namespace clearing {
struct SoundScene {
    float fire{}, fireGain{}, firePan{};
    float windSpeed{}, windPan{};
    bool indoors{};
    float sizzle{}, bubbles{}, panGain{}, panDirection{};
};

// Position determines air speed. Listener orientation only affects the stereo image.
inline SoundScene listen(const Walker &ear, WindSample air, double intensity, const Hearth *stove = nullptr) {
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
    return scene;
}

class WindSound : public SoundSource {
    Noise noise{328013}, weather{419243};
    Band low, middle, leaves;
    Swell gust, gustDetail;
    float open{}, sheltered{};

  public:
    float tick(float outside, float intake) {
        // Crossfade across the threshold. The cabin passes far less high end.
        open = follow(open, outside, .0009f);
        sheltered = follow(sheltered, intake, .0009f);
        float swell = gust.tick(weather, 31000);
        float movement = gustDetail.tick(weather, 8500);
        float body = low.filter(noise.bipolar(), .016f, .043f);
        float detail = middle.filter(noise.bipolar(), .067f, .115f);
        float rustle = leaves.filter(noise.bipolar(), .18f, .29f);
        float roll = body * (.58f + .6f * swell);
        float air = detail * (.15f + .18f * movement);
        return open * (roll + air + rustle * (.064f + .075f * swell * movement)) +
               sheltered * (.4f * roll + .085f * air);
    }
};

class WaterSound : public SoundSource {
    Noise events{56378}, fizz{67432}, spray{88451};
    Band rush, air;
    Swell swirl, shimmer;
    float envelope{}, sustained{};
    float phase{}, pitch{}, amplitude{};
    float cluster{}, burst{}, fall{}, grain{}, previous{};

    float droplets(float intensity) {
        // Fast onset, softer release. Two independently moving bands of spray
        // carry most of the sound. Keep occasional fine impacts underneath.
        envelope = follow(envelope, intensity, intensity > envelope ? .0016f : .0014f);
        // Emphasize the first rush of spray as water hits iron. Let sustained
        // hiss and the individual impacts settle back to their usual levels.
        sustained = follow(sustained, intensity, .00014f);
        if (!envelope && !burst)
            return 0;
        float soft = rush.filter(spray.bipolar(), .075f, .24f);
        float bright = air.filter(spray.bipolar(), .23f, .5f);
        float accent = 1.f + .33f * std::max(0.f, envelope - sustained);
        float wash = accent * envelope * (soft * (.16f + .18f * swirl.tick(spray, 5100)) +
                                 bright * (.035f + .06f * shimmer.tick(spray, 1400)));
        if (intensity > 0 && fizz.next() * sampleRate < 18 * intensity)
            cluster = .5f + .5f * fizz.next();
        cluster = decay(cluster, .9986f);
        if (intensity > 0 && fizz.next() * sampleRate < intensity * (18 + 170 * cluster)) {
            float size = fizz.next();
            burst = (.022f + .09f * size * size) * intensity;
            fall = .982f + .014f * fizz.next();
        }
        if (!burst)
            return wash;
        grain += .5f * (fizz.bipolar() - grain);
        previous += .12f * (grain - previous);
        burst = decay(burst, fall);
        return wash + burst * (grain - previous);
    }

  public:
    float tick(float sizzle, float bubbles) {
        if (events.next() * sampleRate < bubbles * 43) {
            pitch = .057f + .16f * events.next();
            amplitude = .06f + .12f * events.next();
            phase = 0;
        }
        float pop = 0;
        if (amplitude) {
            phase += pitch;
            pitch *= 1.001f;
            amplitude = decay(amplitude, .988f);
            pop = amplitude * std::sin(phase);
        }
        return pop + droplets(sizzle);
    }
};

using StereoFrame = std::array<std::int16_t, 2>;
class WoodlandSound {
    WindSound wind;
    FireSound fire;
    WaterSound water;
    float left{}, right{}, pan{}, waterLeft{}, waterRight{};

  public:
    static constexpr int sampleRate = SoundSource::sampleRate;
    void fill(std::span<StereoFrame> frames, SoundScene scene) {
        auto pcm = [](float x) { return std::int16_t(6000 * std::clamp(x, -1.75f, 1.75f)); };
        // Compress the dynamic range from a trickle to the strongest prevailing wind.
        float level = std::cbrt(std::clamp(scene.windSpeed / 4.25f, 0.f, 1.f));
        for (auto &frame : frames) {
            left = SoundSource::follow(left, scene.fireGain * (1 - scene.firePan), .002f);
            right = SoundSource::follow(right, scene.fireGain * (1 + scene.firePan), .002f);
            pan += .001f * (scene.windPan - pan);
            float f = fire.tick(scene.fire);
            float w = wind.tick(scene.indoors ? 0 : level, scene.indoors ? level : 0);
            waterLeft = SoundSource::follow(waterLeft, scene.panGain * (1 - scene.panDirection), .002f);
            waterRight = SoundSource::follow(waterRight, scene.panGain * (1 + scene.panDirection), .002f);
            float liquid = water.tick(scene.sizzle, scene.bubbles);
            frame = {pcm(left * f + (1 - pan) * w + waterLeft * liquid),
                     pcm(right * f + (1 + pan) * w + waterRight * liquid)};
        }
    }
};
} // namespace clearing
