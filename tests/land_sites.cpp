#include "land_sites.hpp"
#include "geology.hpp"
#include <cmath>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing::shared;
using spatial::Rock;
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Land controls at line "+std::to_string(where.line()));
}
void survey() {
    LandSite cave(Trial::caveSurvey);
    check(cave.sample()[2] && cave.sample()[3]==59);
    for(int i=0;i<4;++i) {
        check(cave.key('K'));
        check(bool(cave.sample()[2])==(i!=2));
    }
    check(cave.key('X'));
    auto mined=cave.sample();
    check(mined[4]==unsigned(Rock::air) && mined[5]==3300);
    for(int span:{16000,64000,1000,4000}) {
        check(cave.key('V'));
        auto v=cave.sample();
        check(v[0]==span && v[5]==mined[5] && v[6]!=v[7] && v[7]==unsigned(Rock::unknown));
    }
    check(cave.key('X') && cave.sample()[4]==unsigned(Rock::copper));
    LandSite probe(Trial::signedProbe);
    auto first=probe.sample();
    check(first[0]==unsigned(Rock::copper) && first[1]==3.5 && first[2]==unsigned(Rock::unknown));
    check(probe.key('V') && probe.sample()[2]==first[0]);
    check(probe.key('X') && probe.sample()[2]==first[2] && probe.sample()[1]==4.5);
    check(probe.key('V') && probe.sample()[2]==unsigned(Rock::air));
    check(probe.key('C') && probe.sample()[5]==1 && probe.sample()[2]==first[2]);
    check(probe.key('X') && probe.sample()[1]==first[1]);
    check(probe.key('T') && probe.sample()[6] && probe.sample()[1]>1 && probe.sample()[7]==0);
    check(probe.key('T') && !probe.sample()[6]);
    check(probe.key('X') && probe.key('T') && probe.sample()[7]==1);
}
void cutting() {
    LandSite tunnel(Trial::bore);
    check(tunnel.key('X'));
    auto q=tunnel.sample();
    // 2.5 x 3.5 m minus two triangular shoulders, through two metres of rock.
    check(q[0]==2*(2.5*3.5-1) && q[0]==q[6]+q[7]);
    check(q[2]==6.5 && q[3]==.4375);
    check(!tunnel.key('V') && tunnel.sample()==q && tunnel.key('X') && tunnel.sample()[0]==0);
    check(tunnel.key('V') && tunnel.key('X') && tunnel.sample()[3]>q[3]);
    LandSite a(Trial::outcrop),b(Trial::outcrop);
    check(a.key('X') && b.key('V'));
    double box=a.sample()[0],wedge=b.sample()[0];
    check(box==.125 && wedge==box/2);
    check(a.key('V') && b.key('X'));
    q=a.sample();
    check(q[0]==b.sample()[0] && q[1]==b.sample()[1] && q[0]<box+wedge);
    check(q[4]+q[5]==q[0] && a.key('V') && a.sample()[0]==box && a.key('X') && a.sample()[0]==0);
}
void strata() {
    LandSite tiles(Trial::shapedRidge);
    auto height=tiles.sample()[3];
    check(tiles.key('V') && std::abs(height+tiles.sample()[3]-1)<1e-12);
    check(tiles.key('X') && std::abs(tiles.sample()[4]-1./256)<1e-10);
    check(!tiles.key('K') && tiles.key('X') && !tiles.sample()[4]);
    LandSite folds(Trial::foldedRidge);
    double seam=folds.sample()[7];
    check(folds.key('X') && folds.key('V'));
    // Integrate the curved diagonal over the 5 by 5 knot basis.
    double volume=.625/16;
    for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j)volume+=(1.-(i-j)*(i-j)/16.)/16.;
    auto q=folds.sample();
    check(std::abs(q[0]+q[1]-volume)<1.e-9 && q[2]!=q[3] && q[7]==seam-1.625);
    check(folds.key('C') && folds.sample()[0]==q[0] && folds.sample()[3]==q[3]);
    LandSite tower(Trial::fittedTower);
    for(unsigned view:{45u,43u,22u}) {
        check(tower.sample()[0]==view && tower.sample()[7] && tower.key('X'));
        auto changed=tower.sample();
        check(changed[2]>0 && changed[3]>0 && tower.key('C'));
        check(tower.sample()[2]==changed[2] && tower.sample()[3]==changed[3] && tower.key('K'));
    }
}
void relief() {
    LandSite west(Trial::habitat);
    auto low=west.sample();
    check(west.key('J'));
    auto high=west.sample();
    check(high[2]==low[2] && high[5]<low[5] && std::abs(high[4]-low[4]-100)<1.e-9);
    unsigned seen=0;
    for(unsigned i=0;i<spatial::Geology::westViews+16;++i) {
        check(west.key('K'));
        seen|=1u<<unsigned(west.sample()[2]);
    }
    check(seen==0xffffu);
    LandSite tile(Trial::regionalTile);
    auto base=tile.sample();
    check(base[6]==33*33 && tile.key('V') && tile.sample()[2]<base[2]);
    check(tile.key('V') && tile.sample()==base && tile.key('C') && tile.sample()[4]==base[4]);
    LandSite peak(Trial::massif);
    auto first=peak.sample();
    check(peak.key('K') && peak.sample()[3]<first[3]);
    check(peak.key('K') && peak.key('K') && peak.sample()[7]==385*385);
    check(peak.key('K') && peak.sample()==first);
    check(peak.key('V') && peak.sample()[3]!=first[3]);
}
}

int main() {
    survey();
    cutting();
    strata();
    relief();
    std::cout<<"Survey controls checked\n";
}
