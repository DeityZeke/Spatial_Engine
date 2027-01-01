#pragma once
#include "tooth_contact.hpp"
namespace spatial::mechanics::teeth {
struct Contact {
    double gap=-1e9,ja{},jb{};
    Vec point{},normal{};
    unsigned a{},b{};
};
struct Contacts {
    std::array<Contact,16> near;
    unsigned count{};
};
// Both shapes must have the same generated flank sampling.
Contacts query(const Gear &,const Gear &,const GearShape &,const GearShape &,double angleA,double angleB,
               double spacing,uint32_t missingA,uint32_t missingB,double reach,bool masks,ContactStats &);
}
