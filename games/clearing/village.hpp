#pragma once
#include "clearing.hpp"

namespace clearing {
// The host edits one cabin in local coordinates. Swapping focus never changes
// a site's identity, physical placement or order in the atmospheric step.
struct Village {
    static constexpr unsigned columns = 5, playable = 20;
    enum class Start { idle, cooking, mixed };
    struct Lot {
        World stored;
        Openings air;
        Vec origin;
        std::shared_ptr<const Scene> exterior;
        Shell shell;
    };
    World current;
    std::vector<Lot> lots;
    unsigned focus{};
    Style provider{};
    World &house(unsigned i) { return i == focus ? current : lots.at(i).stored; }
    const World &house(unsigned i) const { return i == focus ? current : lots.at(i).stored; }
    explicit operator bool() const { return !lots.empty(); }
    Village() = default;
    Village(Style, unsigned count, Start, double spacing = 1, bool graphics = false, bool walls = false);
    // Stage one replacement lot. The active frame is only changed for a local edit.
    void movePanel(unsigned plot, bool rack, const Walker &, Frame &active);
    void prepareWallTrial();
    // True if consumed fuel changed the geometry of a lot.
    bool tick(AtmosphereWork *work = nullptr, OutdoorSearch = OutdoorSearch::shared);
    void rebuild(unsigned i, bool graphics = false);
    static Scene backdrop();
    void apply(Action);
    unsigned fires() const;
    double smoke(Vec point) const;
    // Called after walking. At a lot boundary rebase the eye, or stop a carried log.
    bool cross(Walker &, const Frame &departing);
    save::Bytes encode(const Walker &) const;
    static Village decode(std::span<const std::uint8_t>, Style, Walker &, bool walls = false);
};
} // namespace clearing
