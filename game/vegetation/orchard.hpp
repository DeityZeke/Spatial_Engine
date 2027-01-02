#pragma once
#include "forest.hpp"

namespace clearing::forest {
// A normalized mid-plane section sampled from an authored blade. Keep its
// width separate from the fold, bow, attachment and colour of an occurrence.
struct Outline {
    std::array<float,33> span{};
    double width(double u) const {
        double f=std::clamp(u,0.,1.)*32;
        int i=std::min(31,int(f));
        return std::lerp(span[i],span[i+1],f-i);
    }
};
struct Bough {
    Vec start,end;
    double radius,tip,socket;
    unsigned parent;
    enum Role {leader,root,limb,twig,spray} role;
    bool field=false;
};
struct CrownModel {
    std::vector<Bough> source;
    std::vector<Word> words;
    Specimen report;
    double sourceMs{},fieldMs{},packMs{},carveMs{};
    size_t fieldBytes{},reliefBytes{};
};
// Collect real field cuts for bounded section comparisons, without carving.
struct Trial {Vec a,b;double start,tip;};
std::vector<Word> trialField(const std::vector<Trial> &sections);
struct Shoot {
    Vec socket,axis,span;
    double length,width,bow;
    unsigned parent; // 1-based twig within this bank, zero for a twig
};
struct Sprays {
    std::vector<Shoot> source;
    std::vector<Word> words;
    unsigned pruned{};
};
CrownModel compose(Species kind,unsigned variation,bool bare,bool hybrid=false);
Sprays arrange(Species kind,const Outline &outline);
}
