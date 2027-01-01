#pragma once
#include "checkpoint.hpp"

namespace clearing {
// Four independent owners. No second list of installed or stored materials.
class Workshop {
    using Board = std::shared_ptr<const spatial::MaterialAssembly>;
    std::array<Board, 4> boards;
    static spatial::Rigid pose(int slot);

  public:
    static constexpr int count = 4, slots = 12;
    static constexpr unsigned first = 800;
    static constexpr double left = 1.546875, right = 2.703125, bottom = 1.3125, top = 2.1875;
    static constexpr unsigned wood[count]{0x04b36a35, 0x049c532a, 0x04c58042, 0x04a65d31};
    Workshop();
    static spatial::Box bounds(int slot);
    static const char *site(int slot);
    const spatial::SolidPart &board(int index) const { return boards.at(index)->solid(); }
    int slot(int index) const;
    int occupant(int slot) const;
    int aim(spatial::Vec eye, spatial::Vec direction) const;
    const char *blocked(int index, int dest, spatial::Vec eye) const;
    void move(int index, int dest, spatial::Vec eye);
    void section(spatial::Vec eye);
    spatial::save::Bytes encode() const;
    static Workshop decode(std::span<const std::uint8_t>, spatial::Vec eye);
};
} // namespace clearing
