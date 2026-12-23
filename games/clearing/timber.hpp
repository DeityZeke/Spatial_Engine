#pragma once
#include "transfer.hpp"
#include "records.hpp"

namespace clearing {
// Fixed cutting pattern. The index of a quarter in the original beam is its identity.
class Timber {
  public:
    static constexpr unsigned first = 1200;
    enum class Place : unsigned { uncut, bench, hand, fire, spent };
    static constexpr int sections = 3, count = 4 * sections;
    static constexpr double length = .25, width = .125, density = 384, specificHeat = 1500, initialC = 12;
    static constexpr double yield = 16800000, pieceKg = length * width * width * density / 4,
                            pieceJ = pieceKg * yield;
    struct Piece {
        Place place{};
        double chemicalJ{};
        double kg() const { return chemicalJ / yield; }
        double thermalJ() const { return kg() * specificHeat * initialC; }
    };
    int remaining() const { return sections - made / 4 - int(billet); }
    bool onBlock() const { return billet; }
    int find(Place) const;
    int number(Place) const;
    const Piece &piece(int i) const { return pieces.at(i); }
    bool saw(spatial::EditBudget budget = {});
    bool split(spatial::EditBudget budget = {});
    bool take(int i);
    bool putBack();
    bool load();
    double loadedJ() const;
    // Retain the specified share of loaded chemical energy after a successful step.
    void burnTo(double remainingJ) noexcept;
    double consumedKg() const;
    double ashKg() const { return consumedKg() * .01; }
    double exhaustKg() const { return consumedKg() - ashKg(); }
    void write(spatial::records::Writer &) const;
    static Timber read(spatial::records::Reader &);

  private:
    std::array<Piece, count> pieces{};
    int made{};
    bool billet{};
};
} // namespace clearing
