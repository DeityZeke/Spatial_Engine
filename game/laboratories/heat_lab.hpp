#pragma once
#include "clearing.hpp"
#include "checkpoint.hpp"

namespace clearing {
struct HeatLab {
    MaterialAssembly material;
    const ThermalBody &body() const { return material.solid().body; }
    struct Slot {
        int index;
        bool offset, spin;
    };
    std::map<DomainId, Slot> slots;
    DomainId selected{};
    int sizeSteps = 7;
    const SolidPart *piece() const { return selected ? &material.part(selected) : nullptr; }
    Slot slot() const { return slots.at(selected); }
    void chooseNext();
    bool divide();
    void toggleCut();
    void insert(DomainId source, Box cut);

    Walker orbit{{}, -.74, -.52};
    int pulse = 80, mode = 0;
    std::uint64_t ticks = 0;
    save::Bytes saveState() const;
    static HeatLab restore(Style, std::span<const std::uint8_t>);
    bool paused = false, cooling = false, shifted = false, turned = false;
    double mergedSpread = 0;
    explicit HeatLab(Style);
    void move(bool shift, bool turn);
    // Consume a tick with no physical work. A due tick leaves state untouched.
    bool consumeIdleTick() noexcept;
    void tick();
};
} // namespace clearing
