#include "timber.hpp"
namespace clearing {
using namespace spatial;
using records::valid;
namespace {
MaterialAssembly beam(int n) {
    return {SolidGeometry::boxes,
            1000,
            {},
            {{{{}, {Timber::length * n, Timber::width, Timber::width}},
              Timber::density,
              Timber::specificHeat,
              .13,
              Timber::initialC}},
            0};
}
double chemical(const SolidPart &solid, int quarters) {
    auto inv = solid.inventory();
    valid(inv.mass == quarters * Timber::pieceKg &&
          inv.energy == inv.mass * Timber::specificHeat * Timber::initialC);
    return inv.mass * Timber::yield;
}
} // namespace
int Timber::find(Place p) const {
    for (int i = 0; i < count; i++)
        if (pieces[i].place == p)
            return i;
    return -1;
}
int Timber::number(Place p) const {
    return int(std::count_if(pieces.begin(), pieces.end(), [=](auto &v) { return v.place == p; }));
}
bool Timber::saw(EditBudget budget) {
    int n = remaining();
    if (!n || billet || find(Place::hand) >= 0 || find(Place::bench) >= 0)
        return false;
    auto stock = beam(n);
    if (n > 1) {
        stock.cutFrom(1000, {{length * (n - 1), 0, 0}, {length * n, width, width}}, 1001, nullptr, budget);
        chemical(stock.part(1001), 4);
    }
    chemical(stock.solid(), 4 * std::max(1, n - 1));
    billet = true;
    return true;
}
bool Timber::split(EditBudget budget) {
    if (!billet)
        return false;
    // Publish only after all three cuts and the retained fourth piece validate.
    auto block = beam(1);
    auto next = pieces;
    for (int j = 0; j < 4; j++) {
        if (j < 3) {
            Vec lo{0, (j % 2) * width / 2, (j / 2) * width / 2};
            block.cutFrom(1000, {lo, lo + Vec{length, width / 2, width / 2}}, 1001 + j, nullptr, budget);
        }
        next[made + j] = {Place::bench, chemical(j < 3 ? block.part(1001 + j) : block.solid(), 1)};
    }
    pieces = next;
    made += 4;
    billet = false;
    return true;
}
bool Timber::take(int i) {
    if (i < 0 || i >= count || pieces[i].place != Place::bench || find(Place::hand) >= 0)
        return false;
    pieces[i].place = Place::hand;
    return true;
}
bool Timber::putBack() {
    int i = find(Place::hand);
    if (i < 0)
        return false;
    pieces[i].place = Place::bench;
    return true;
}
bool Timber::load() {
    int i = find(Place::hand);
    if (i < 0)
        return false;
    pieces[i].place = Place::fire;
    return true;
}
double Timber::loadedJ() const {
    double j = 0;
    for (auto &p : pieces)
        if (p.place == Place::fire)
            j += p.chemicalJ;
    return j;
}
void Timber::burnTo(double left) noexcept {
    if (!(left >= 0))
        return;
    // Burn in ascending original cut order. Assign the remainder from the back
    // so the final fraction is retired exactly, even across a piece boundary.
    for (auto it = pieces.rbegin(); it != pieces.rend(); ++it)
        if (it->place == Place::fire) {
            it->chemicalJ = std::min(it->chemicalJ, left);
            left -= it->chemicalJ;
            if (!it->chemicalJ)
                it->place = Place::spent;
        }
}
double Timber::consumedKg() const {
    double kg = 0;
    for (int i = 0; i < made; i++)
        kg += pieceKg - pieces[i].kg();
    return kg;
}
void Timber::write(records::Writer &w) const {
    w.put(made);
    w.put(billet);
    for (int i = 0; i < made; i++) {
        w.put(unsigned(pieces[i].place));
        w.real(pieces[i].chemicalJ);
    }
}
Timber Timber::read(records::Reader &r) {
    auto size = r.get(), cut = r.get();
    valid(size <= count && size % 4 == 0 && cut <= 1 && size + 4 * cut <= count);
    Timber t;
    t.made = int(size);
    t.billet = cut != 0;
    for (int i = 0; i < t.made; i++) {
        Piece p{Place(r.get()), r.real()};
        switch (p.place) {
        case Place::bench:
        case Place::hand:
            valid(!cut && i >= t.made - 4 && p.chemicalJ == pieceJ);
            break;
        case Place::fire:
            valid(p.chemicalJ > 0 && p.chemicalJ <= pieceJ);
            break;
        case Place::spent:
            valid(p.chemicalJ == 0);
            break;
        default:
            valid(false);
        }
        t.pieces[i] = p;
    }
    valid(t.number(Place::hand) <= 1);
    return t;
}
} // namespace clearing
