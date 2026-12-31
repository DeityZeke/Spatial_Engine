#pragma once
#include "landscape.hpp"
#include "space_flow.hpp"

namespace formations {
// Sixteen momentum-bearing sections share a wet interface with each
// adjacent neighbour. The two settled pools have no axial velocity.
class Delta {
public:
    static constexpr unsigned rows=16,bowl=rows,plain=bowl+1,count=plain+1;
    static constexpr int x0=876,x1=940,bankX=968,x2=1000,z0=968,z1=1008,center=988,pitch=4;
    static constexpr double ceiling=98.75,cutHeight=.5;
    double level(unsigned i) const {return kg(i)?stage.at(i):-1000.;}
    double bottom(unsigned i) const {return cells.at(i).bottom();}
    double capacity(unsigned i,double y=ceiling) const {return cells.at(i).capacity(y);}
    double speed(unsigned i) const {return i<rows && kg(i)?momentum[i]/kg(i):0.;}
    double kg(unsigned i) const {return water.at(i).kg;}
    spatial::Liquid contents(unsigned i) const {return water.at(i);}
    double sill() const {return pass.sill();}
    double spill() const {return over;}
    double inlet() const {return entry;}
    double soil() const {return cut()?8.:0.;}
    bool cut() const {return lowered;}
    const spatial::Inventory &earth() const {return parcel;}
    size_t storageBytes() const;
    double height(const Landscape &land,int i,int j) const;
private:
    friend class DryFork;
    std::array<spatial::CapacityCurve,count> cells;
    std::array<spatial::Liquid,count> water{};
    std::array<double,count> stage{};
    std::array<double,rows> momentum{};
    std::array<std::array<double,3>,rows+1> faces{};
    spatial::SpaceFlow pass;
    spatial::Inventory parcel{};
    bool lowered{};
    double over{},entry{};
    std::uint32_t stamp{};
    void measure(const Landscape &,bool initial);
    spatial::Liquid total() const;
};
} // namespace formations
