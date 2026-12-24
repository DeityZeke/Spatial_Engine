#pragma once
#include <algorithm>
#include <cstdint>
#include <span>

namespace clearing {
// Presentation only. Noise and envelope state never enter the world or replay.
struct FireSound {
    static constexpr int sampleRate = 24000;
    std::uint32_t seed = 179;
    float rumble{}, air{}, crackle{}, flame{}, draft{};
    void fill(std::span<std::int16_t> samples, float intensity, float litresPerSecond) {
        for (auto &out : samples) {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            float noise = (seed >> 8) / 8388608.f - 1.f;
            flame += .002f * (intensity - flame);
            draft += .002f * (std::clamp(litresPerSecond / 30.f, 0.f, 1.f) - draft);
            rumble += .038f * (noise - rumble);
            air += .32f * (noise - air);
            crackle *= .987f;
            if (noise > 1.f - .0007f * flame)
                crackle = .16f + .5f * ((seed & 255) / 255.f);
            out = std::int16_t(5400 * (flame * (rumble + crackle * noise) + draft * .21f * air));
        }
    }
};
} // namespace clearing
