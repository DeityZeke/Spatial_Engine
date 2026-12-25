#pragma once
#include "air_field.hpp"
#include "clearing.hpp"
namespace clearing {
struct DraftSite {
    AirField air;
    std::optional<BoundaryHeat> lastHeat;
    void step();
    static constexpr int stock=36;
    int axis=0, cursor[3]{2,0,3}, held=-1;
    bool editing=false;
    DraftSite();
    static Box plane(int,int,int,int);
    Box target() const {return plane(cursor[0],cursor[1],cursor[2],axis);}
    int occupant(Box) const;
    void arrange(int);
    bool toggle();
    save::Bytes checkpoint() const;
    void restore(records::View);
    double lift() const;
    Scene scene(Style) const;
};
}
