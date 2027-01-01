#include "geometry_sites.hpp"
#include "replay_station.hpp"
#include <cmath>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing::shared;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("geometry site check at line "+std::to_string(loc.line()));
}
void exercise(Trial id,std::string_view keys) {
    GeometrySite site(id);
    ReplayStation record(id);
    for(auto &line:geometryLines(id,site.sample()))std::cout<<line<<std::endl;
    for(auto key:keys) {
        check(site.key(key) && record.key(key));
        auto m=site.sample();
        check(m==record.sample());
        auto branch=site;
        site.advance(1);
        record.advance();
        check(branch.sample()==m && site.sample()==record.sample());
        check(ReplayStation::restore(id,record.checkpoint()).sample()==site.sample());
        for(auto &line:geometryLines(id,site.sample()))std::cout<<line<<std::endl;
    }
}
}
int main() {
    using enum Trial;
    exercise(closest,"VRX");
    GeometrySite rays(closest);
    check(rays.sample()[0]==1 && rays.sample()[1]==4 && rays.sample()[2]);
    check(rays.key('V') && !rays.sample()[2] && rays.sample()[0]==1);
    check(rays.key('R') && rays.sample()[0]==1);
    check(rays.key('X') && rays.sample()[0]==3 && rays.sample()[2]);
    exercise(stoveProbe,"JVK");
    GeometrySite probe(stoveProbe);
    auto first=probe.sample();
    bool shaped=false;
    check(first[5]==843241 && first[6]==9332);
    for(unsigned n=0;n<first[4];++n) {
        auto a=probe.sample();
        shaped|=a[1]>0;
        check(probe.key('V'));
        auto b=probe.sample();
        check(a[0]==b[0] && a[1]==b[1] && std::abs(b[2]-a[2]-10)<1.e-8);
        check(probe.key('V') && probe.key('K'));
    }
    check(shaped && probe.sample()==first);
    for(auto id:{stoveFaces,archEdit}) {
        exercise(id,"XVX");
        GeometrySite patch(id);
        auto clean=patch.sample();
        check(patch.key('X') && patch.sample()[3]>0 && patch.sample()[1]!=clean[1]);
        check(patch.key('X') && patch.sample()==clean);
    }
    exercise(stoveCopies,"XKXJX");
    GeometrySite copies(stoveCopies);
    auto base=copies.sample();
    check(copies.key('X') && copies.sample()[4]>base[4] && copies.sample()[5]==base[5]);
    check(copies.sample()[1]==1 && copies.sample()[2]>0 && copies.key('X') && copies.sample()==base);
    exercise(cabinBuild,"VXB");
    GeometrySite cabin(cabinBuild);
    auto closed=cabin.sample();
    check(cabin.key('V') && closed[7] && !cabin.sample()[7] && cabin.sample()[3]>closed[3]);
    exercise(panelMove,"XFX");
    GeometrySite exchange(panelMove);
    auto hot=exchange.sample();
    check(exchange.key('X'));
    auto moved=exchange.sample();
    check(hot[0]!=moved[0] && hot[1]==moved[1] && hot[2]==moved[2] && hot[3]==moved[3]);
    check(hot[6]==moved[7] && hot[7]==moved[6] && hot[6]!=hot[7]);
    exchange.advance(1);
    check(exchange.sample()[4]==0 && exchange.sample()[5]>0);
    exercise(oakStock,"XYXYR");
    GeometrySite tree(oakStock);
    auto mass=tree.sample()[0];
    check(!tree.key('Y') && !tree.key('R'));
    check(tree.key('X') && tree.key('Y'));
    auto packed=tree.sample();
    check(packed[2]==.375 && std::abs(packed[0]+packed[1]+packed[2]-mass)<1.e-9);
    check(!tree.key('R') && tree.sample()==packed);
    check(tree.key('Y') && tree.key('R') && !tree.key('R'));
    check(tree.sample()[0]==mass && !tree.sample()[1] && !tree.sample()[2]);
}
