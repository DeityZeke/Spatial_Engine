#pragma once
#include "spill.hpp"

namespace spatial {
class SettledBasin;
class BasinChannel;
// Depth-averaged, constant-width channel along a horizontal frame's +X.
// Each section owns its liquid and longitudinal momentum. No second
// inventory for the material represented by a moving current.
class OpenChannel {
    friend class BasinChannel;
    // One terminal face. Its pool and spill receipt are staged by the
    // enclosing owner and never outlive the current advance.
    struct Terminal {
        SettledBasin &pool;
        Liquid overflow;
        double bed,storageLength,open;
        double netKg{},impulse{};
    };
    double advanceWith(Terminal *);
    struct Section {
        double bed{};
        Liquid stock{};
        double momentum{},rate{};
        double speed() const {return stock.kg?momentum/stock.kg:0.;}
    };
    std::vector<Section> cells;
    Rigid frame;
    double width,dx;
    unsigned barrier{};
    double aperture{1};
    Liquid added{},removed{};
    records::U64 tick{};
    bool still{};
    void validate(const Section &) const;
    bool equilibrium() const;
public:
    static constexpr double dt=SpillField::dt;
    OpenChannel(unsigned count,double width,const Domains &bed,Rigid frame={},double spacing=1.);
    // The gate spans the face before section i. Fraction is open width
    // divided by total width. The remaining width is a reflecting wall.
    void gate(unsigned i,double fraction);
    double opening() const {return aperture;}
    unsigned gateIndex() const {return barrier;}
    double gateForce() const; // net hydrostatic force towards +X, N
    void pour(unsigned i,Liquid,double speed=0);
    Liquid drain(unsigned i,double kg);
    // Returns the net impulse from bed steps, closed ends and gate in N s.
    double advance();
    bool resting() const {return still;}
    double seconds() const {return tick*dt;}
    double floor(unsigned i) const {return cells.at(i).bed;}
    double storedKg(unsigned i) const {return cells.at(i).stock.kg;}
    double depth(unsigned i) const;
    double level(unsigned i) const {return floor(i)+depth(i);}
    double velocity(unsigned i) const {return cells.at(i).speed();}
    double discharge(unsigned i) const {return cells.at(i).rate;} // last step mean m³/s across right face
    double temperature(unsigned i) const;
    Liquid inventory() const;
    double m3() const;
    double momentum() const;
    double energy() const; // kinetic plus gravitational, J relative to frame
    size_t storageBytes() const {return sizeof(*this)+cells.capacity()*sizeof(Section);}
    save::Bytes checkpoint() const;
    static OpenChannel restore(records::View,OpenChannel geometry);
};
} // namespace spatial
