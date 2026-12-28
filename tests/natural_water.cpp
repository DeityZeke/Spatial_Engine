#include "valley.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using spatial::examples::Valley;
namespace {
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok) throw std::runtime_error("natural water check at "+std::to_string(p.line()));
}
void close(double a,double b,double tolerance=1e-9,std::source_location p=std::source_location::current()) {
    check(std::abs(a-b)<=tolerance,p);
}
void reject(auto action) {
    try {action();} catch(const std::invalid_argument &) {return;}
    check(false);
}
save::Bytes tamper(save::Bytes bytes,unsigned offset,unsigned value) {
    // Test semantic checks independently of the accidental-corruption guard.
    auto put=[&](size_t i,unsigned x){
        for(unsigned k=0;k<4;++k) bytes.at(i+k)=std::uint8_t(x>>(8*k));
    };
    put(offset,value);
    put(bytes.size()-4,records::checksum(records::View(bytes).first(bytes.size()-4)));
    return bytes;
}
Domains terrain(unsigned width,std::vector<double> floors,bool grid=true,int gap=-1) {
    Scene s;
    for(unsigned i=0;i<floors.size();++i) {
        double x=i%width,z=i/width;
        Box solid{{x,-2,z},{x+1,floors[i],z+1}};
        if(int(i)==gap) s.unavailable.push_back(solid);
        else s.items.push_back({i+1,grid?Shape(alignedBox(solid)):Shape(solid),0});
    }
    Domain d{7,0,{},std::make_shared<const Obstacles>(s)};
    return Domains(1,{&d,1});
}
void run(NaturalWater &w,unsigned ticks) {while(ticks--) w.advance();}
void terraces() {
    // Distinct inventories above a stepped bed converge to the same
    // level as the independent W1 area-vs-elevation control.
    auto t=terrain(4,{0.,0.,.5,1.});
    NaturalWater w(4,1,t);
    w.pour(0,{1000,0});
    run(w,10);
    check(w.resting() && w.wet()==2 && w.storedM3(2)==0);
    close(w.level(1),.5);
    SettledBasin oracle({{{0,0,0},{2,3,1}},{{2,.5,0},{3,3,1}},{{3,1,0},{4,3,1}}});
    Liquid fill{4500,3500*200000.};
    oracle.pour(fill);
    w.pour(0,{3500,3500*200000.});
    run(w,600);
    check(w.resting());
    for(unsigned i=0;i<4;++i) close(w.level(i),oracle.level(),.0003);
    close(w.inventory().joules,oracle.inventory().joules,1e-4);
    close(w.m3(),4.5);
    auto before=w.checkpoint();
    reject([&]{w.drain(0,9000);});
    reject([&]{w.pour(0,{1,-1});});
    check(w.checkpoint()==before);
    // A full rebuild from the same bed on a second provider must
    // preserve the projected occupancies.
    auto other=terrain(4,{0.,0.,.5,1.},false);
    w.rebase(other);
    check(w.checkpoint()==before);
}
void splitAndRejoin() {
    auto basin=terrain(5,{0,0,0,0,0});
    NaturalWater w(5,1,basin);
    w.pour(0,{5000,1e8});
    check(w.terraces()==1);
    w.rebase(terrain(5,{0,0,3,0,0}));
    check(w.terraces()==3);
    close(w.storedM3(0),2);
    close(w.storedM3(2),1);
    close(w.storedM3(4),2);
    run(w,600);
    close(w.level(0),w.level(4));
    close(w.m3(),5);
    check(w.level(0)<1.26 && w.level(0)>1.24);
    w.drain(0,1000);
    run(w,100);
    check(w.level(4)-w.level(0)>.49);
    w.rebase(basin);
    close(w.level(0),.8);
    close(w.level(4),.8);
    close(w.inventory().joules,8e7,.0001);
    auto before=w.checkpoint();
    reject([&]{w.rebase(terrain(5,{0,0,0,0,0},true,4));});
    reject([&]{NaturalWater::restore(before,terrain(5,{0,0,2,0,0}));});
    check(w.checkpoint()==before);
}
void cascade() {
    auto t=terrain(4,{6,4,0,9});
    NaturalWater w(4,1,t);
    w.pour(0,{100,5000});
    w.advance();
    check(w.flights().size()==1 && w.storedM3(1)==0);
    // NAT1 header, two ledgers, four samples, four terrace batches and count.
    constexpr unsigned firstPacket=20+32+4*8+4*16+4;
    auto launched=w.checkpoint();
    for(auto invalid:{tamper(launched,firstPacket+4,3),  // Non-adjacent landing
                      tamper(launched,firstPacket+8,1),  // Predates the start
                      tamper(launched,firstPacket+24,0), // Impossible launch drop
                      tamper(launched,firstPacket+40,0)}) // Missing sensible heat
        reject([&]{NaturalWater::restore(invalid,t);});
    double first=w.transitM3();
    auto raised=w,remote=w;
    raised.rebase(terrain(4,{6,5,0,9}));
    remote.rebase(terrain(4,{6,4,0,10}));
    constexpr double g=9.81,dt=1./60;
    unsigned early=unsigned(std::ceil(std::sqrt(2./g)/dt));
    unsigned late=unsigned(std::ceil(std::sqrt(4./g)/dt));
    unsigned last=unsigned(std::ceil(std::sqrt(8./g)/dt));
    for(unsigned j=1;j<=late+1+last;++j) {
        w.advance();
        raised.advance();
        remote.advance();
        if(j<early) check(raised.storedM3(1)==0);
        if(j==early) close(raised.storedM3(1),first);
        if(j<late) check(w.storedM3(1)==0);
        if(j==late) close(w.storedM3(1),first);
        if(j<=late+last) check(w.storedM3(2)==0);
        for(unsigned i=0;i<3;++i) close(w.level(i),remote.level(i));
        close(w.transitM3(),remote.transitM3());
    }
    check(w.storedM3(2)>0);
    close(w.inventory().joules,5000);
    auto saved=w.checkpoint();
    auto resumed=NaturalWater::restore(saved,t);
    check(resumed.checkpoint()==saved);
    saved[19]^=1;
    reject([&]{NaturalWater::restore(saved,t);});
    run(w,1000);run(resumed,1000);
    check(resumed.checkpoint()==w.checkpoint());
    check(w.resting() && !w.transitM3());
    close(w.m3(),.1);
    close(w.storedM3(2),.1,.0002);

    // The same first-arrival tick at higher discharge can submerge
    // the next packet too. At 27 travel ticks the second drop has
    // less than 7 mm of free space below it over the raised floor.
    NaturalWater high(4,1,t);
    high.pour(0,{350,5000});
    high.advance();
    high.rebase(terrain(4,{6,5,0,9}));
    run(high,early-1);
    check(high.depth(1)==0);
    auto firstTwo=high.flights()[0].m3+high.flights()[1].m3;
    high.advance();
    close(high.depth(1),firstTwo);
}
void branching() {
    // A pair of equal routes around a dry island joins at the downstream
    // corner. Both route lengths include exactly four face transitions.
    auto t=terrain(3,{1.5,1.,.5,2.,4.,0.,1.5,1.,.5});
    NaturalWater w(3,3,t);
    w.pour(3,{800,0});
    for(unsigned j=0;j<80;++j) {
        w.advance();
        for(unsigned x=0;x<3;++x) close(w.depth(x),w.depth(6+x));
        if(!j) check(w.flows().size()==2 && w.depth(0)>0 && w.depth(6)>0);
        if(j<3) check(!w.depth(5));
    }
    check(w.depth(5)>.1 && !w.depth(4));
    close(w.m3(),.8);
}
void landscape() {
    Valley a;
    auto &w=a.water;
    auto original=a.checkpoint();
    reject([&]{Valley::restore(tamper(original,4,1));}); // Dam disagrees with saved bed
    reject([&]{Valley::restore(tamper(original,4,16));}); // Unknown edit
    check(w.transitM3()>0 && w.level(a.source)>w.floor(a.outlet) && !w.depth(a.cut));
    close(w.m3(),280);
    auto raised=a;
    raised.key('L');
    check(raised.water.transitM3()<w.transitM3());
    auto cut=a;
    cut.key('E');
    run(cut.water,30);
    check(cut.water.level(a.source)<w.level(a.source)-.004);
    cut.key('B');
    run(cut.water,1200);
    check(cut.water.depth(a.cut)>.05 && cut.water.depth(18*a.width+18)>.05);
    a.key('D');
    run(w,1200);
    double height=w.level(a.dam-1);
    check(height>7.4 && w.depth(a.dam+1)<.01 && w.depth(a.dam)<.001);
    a.key('D');
    run(w,30);
    check(w.level(a.dam-1)<height-.1 && w.depth(a.dam+1)>.1);
    a.key('A');close(w.m3(),300);
    a.key('R');close(w.m3(),280);
    for(char key:std::string("BLDEBLDE")) {
        a.key(key);
        run(w,83);
        auto saved=a.checkpoint();
        auto resumed=Valley::restore(saved);
        check(resumed.checkpoint()==saved);
        run(w,39);run(resumed.water,39);
        check(resumed.checkpoint()==a.checkpoint());
        close(w.m3(),280);
        close(w.inventory().joules,280000.*4180*12,.01);
    }
}
}
int main() {
    terraces();splitAndRejoin();cascade();branching();landscape();
}
