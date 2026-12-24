#pragma once
#include <algorithm>
#include <cstdint>

namespace clearing {
// Presentation only. Keep all filter and event state between audio buffers.
struct SoundSource {
    static constexpr int sampleRate = 24000;
    struct Noise {
        std::uint32_t seed;
        float next() {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            return (seed >> 8) / 16777216.f;
        }
        float bipolar() { return 2 * next() - 1; }
    };
    // Two low-pass stages with a slow estimate of the baseline removed.
    struct Band {
        float a{}, b{}, dc{};
        float filter(float x, float low, float high) {
            a += high * (x - a);
            b += high * (a - b);
            dc += low * (b - dc);
            return b - dc;
        }
    };
    struct Swell {
        float value{}, target{};
        int left{};
        float tick(Noise &rng, int period) {
            if (--left <= 0) {
                left = int(period * (.35f + rng.next()));
                target = rng.next();
            }
            value += (target - value) * (4.f / period);
            return value;
        }
    };

    // Flush inaudible tails before they become subnormal on a quiet stove.
    static float decay(float value, float factor) {
        return value < 1e-7f ? 0.f : value * factor;
    }
    static float follow(float current, float target, float step) {
        return target > 0 ? current + step * (target - current) : decay(current, 1 - step);
    }
};

class FireSound : public SoundSource {
    Noise fireNoise{179}, events{9897}, sparks{73456};
    Band low, middle;
    Swell surge, flicker, embers;
    float flame{}, ember{}, fall{}, tone{}, grain{}, burst{};
    float fizz{}, sizzle{};

    float crackle() {
        // A splitting ember is often followed by a few smaller ticks.
        burst = decay(burst, .99955f);
        if (events.next() * sampleRate < (3.4f + burst * 13) * flame) {
            float size = events.next();
            ember = (.11f + .42f * size * size) / (1 + burst);
            fall = .981f + .015f * events.next();
            tone = .32f + .55f * events.next();
            burst = burst > .3f ? .18f : .5f + .5f * events.next();
        }
        grain += tone * (sparks.bipolar() - grain);
        ember = decay(ember, fall);
        // Small, short-lived embers fill some of the spaces between snaps.
        if (sparks.next() * sampleRate < 18 * flame)
            fizz = .018f + .06f * sparks.next();
        fizz = decay(fizz, .991f);
        sizzle += .63f * (sparks.bipolar() - sizzle);
        return ember * grain + fizz * sizzle;
    }

  public:
    float tick(float intensity) {
        flame = follow(flame, intensity, .002f);
        float swell = surge.tick(events, 10400);
        float lick = flicker.tick(events, 1880);
        float bed = embers.tick(events, 7950);
        float body = low.filter(fireNoise.bipolar(), .016f, .043f);
        float detail = middle.filter(fireNoise.bipolar(), .067f, .115f);
        // Keep a little low flame behind the embers. No air supply noise here.
        float fire = body * (.21f + .16f * swell) + detail * (.05f + .09f * lick * lick + .034f * bed);
        return flame * fire + std::min(1.f, 2 * flame) * crackle();
    }
};
} // namespace clearing
