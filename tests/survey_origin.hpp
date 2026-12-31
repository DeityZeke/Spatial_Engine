#pragma once
#include "terrain.hpp"

namespace survey_test {
// The two desktop captures may differ in observer pose. Both have a
// running spring and the raised pass at the end of the first minute.
inline spatial::save::Bytes origin(const char *file) {
    using namespace clearing;
    if(file)return save::read(file);
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    auto &u=*t.uplands;
    auto &s=*u.crown;
    auto p=s.point(s.pass);
    t.visitScenic(w,{p+Vec{2,21,1},p,"Crown"});
    t.paused=true;
    s.feeding=true;
    for(int i=0;i<3600;++i) {
        if(i==1800)u.earthwork(false,w.eye,{});
        t.advance(true);
    }
    records::valid(s.placed() && s.wetCount()>0);
    return t.checkpoint(w);
}
}
