#pragma once
#include "terrain.hpp"

namespace clearing::survey_check {
using Result=std::optional<Terrain::Target>;

// Compare logical fields, including the shaped surface used by excavation.
inline bool samePick(const Result &a,const Result &b) {
    if(!a || !b)return bool(a)==bool(b);
    if(a->cell!=b->cell || a->metres!=b->metres || a->kind!=b->kind ||
       a->region!=b->region || a->passage!=b->passage)return false;
    if(!a->shaped || !b->shaped)return bool(a->shaped)==bool(b->shaped);
    const auto &x=*a->shaped,&y=*b->shaped;
    return x.knot==y.knot && x.metres==y.metres && x.face.triangle==y.face.triangle &&
           x.face.rock==y.face.rock && x.face.group==y.face.group && x.face.part==y.face.part &&
           x.face.knots==y.face.knots && x.face.plane==y.face.plane;
}
inline bool sameBatch(std::span<const Result> expected,std::span<const Result> actual) {
    return std::equal(expected.begin(),expected.end(),actual.begin(),actual.end(),samePick);
}
}
