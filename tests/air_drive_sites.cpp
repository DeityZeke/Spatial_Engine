#include "air_drive_sites.hpp"
#include "replay_station.hpp"
#include <cmath>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing::shared;
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok)throw std::runtime_error("air/drive comparison failed at line "+std::to_string(here.line()));
}
bool near(double a,double b,double eps=1.e-8) {return std::abs(a-b)<eps;}
void run(AirDriveSite &x,unsigned ticks) {
    check(!(ticks%3));
    for(unsigned i=1;i<=ticks;++i)x.advance(i);
}

void finiteFields() {
    AirDriveSite open(Trial::sourceAir),closed(Trial::sourceAir);
    check(closed.key('V'));
    run(open,60);run(closed,60);
    auto a=open.sample(),b=closed.sample();
    check(a[0]>.1 && a[1]>0 && b[0]==0 && b[5]==0);
    check(a[2]>12 && a[3]<20.9);
    // One second, 1.25 g/s, at most 2.10 g of soot per kg of dry fuel.
    check(a[4]>0 && a[4]<=2.625+1.e-9);
    AirDriveSite front(Trial::airPair);
    run(front,240);
    auto f=front.sample();
    check(f[0]<f[1] && f[1]==12*12*12 && f[2]>0 && f[3]>0);
    check(f[4]>0 && f[5]>0 && near(f[4],f[5],.11));
    check(f[6]>0 && f[7]>0 && f[6]<6300 && f[7]<6300);
}

void partitions() {
    AirDriveSite soot(Trial::canopyAir),thermal(Trial::wallAir);
    run(soot,120);
    auto s=soot.sample();
    check(s[1]<s[0] && s[0]==s[2]);
    check(s[5]>0 && s[5]<100 && s[6]>0 && s[6]<100);
    check(near(s[3],.0025*.00210*1.e6,.001) && near(s[3],s[4],.001));
    run(thermal,240);
    auto h=thermal.sample();
    // Atmospheric share of two and a half grams of wood at 16.8 MJ/kg.
    check(near(h[2]+h[4]+h[5],.0025*16.8e6*.6));
    check(h[0]>h[1] && h[4]>0 && h[5]>0 && near(h[6],0));
}

void diffusion() {
    AirDriveSite open(Trial::fuelAir),slit(Trial::fuelAir),closed(Trial::fuelAir),passive(Trial::fuelAir);
    check(slit.key('X') && closed.key('X') && closed.key('X') && passive.key('V'));
    run(open,3);run(slit,3);run(closed,3);run(passive,3);
    auto a=open.sample(),b=slit.sample(),c=closed.sample(),d=passive.sample();
    // D dt / dx^2 across one face, using a half-metre edge.
    constexpr double diff=.05/(.5*.5);
    check(near(a[0],-60*.02*diff) && near(a[1],.04*diff));
    // The cold deposit also drives a pressure solve when the screen is
    // present. The 1/32 opening fraction scales only the mixing term.
    check(b[0]<0 && b[0]>a[0]/10 && b[1]>0 && b[1]<a[1]/10 && b[4]>0);
    check(c[0]==0 && c[1]==0 && d[0]==0 && near(a[1],d[1]));
    check(open.key('R'));run(open,3);check(open.sample()[4]>0);
}

void restore() {
    ReplayStation s(Trial::residualAir);
    for(unsigned i=0;i<48;++i)s.advance();
    // Change the *next* aperture while the pressure history belongs to
    // the preceding geometry. The subsequent solve sees the new boundary.
    check(s.key('V') && s.key('C') && s.key('R'));
    auto copy=ReplayStation::restore(Trial::residualAir,s.checkpoint());
    for(unsigned i=0;i<60;++i) {
        s.advance();copy.advance();
        auto p=s.sample();
        check(p==copy.sample() && p[0]==p[1] && p[2]>=1 && p[3]>0 && p[4]==0 && p[5]==0);
        if(i==20) {
            check(s.key('C') && copy.key('C'));
            check(s.key('V') && copy.key('V'));
        }
        for(int j=0;j<8;++j)check(s.sample()==copy.sample());
    }
    check(s.sample()[2]==2 && s.sample()[0]<0);
}

void mills() {
    AirDriveSite crossed(Trial::bearingDrive);
    run(crossed,120);
    auto a=crossed.sample();
    check(a[0]>a[1] && a[1]>0 && a[2]>0 && a[3]>0 && a[4]>0 && a[6]);
    check(crossed.key('V'));
    run(crossed,60);
    auto detailed=crossed.sample();
    check(!detailed[6] && detailed[2]==a[2] && detailed[0]-a[0]==detailed[1]-a[1]);
    AirDriveSite shared(Trial::toothDrive);
    run(shared,120);
    auto p=shared.sample();
    check(p[0]==p[1] && p[2]>0 && p[3]>0 && !p[4] && p[5] && p[6]>0);
    AirDriveSite moved(Trial::toothDrive);
    check(moved.key('G'));
    auto q=moved.sample();
    check(q[6]==p[6] && !q[5] && q[7]);
    check(moved.key('G') && moved.key('V') && moved.sample()[5]);
    run(moved,120);
    check(moved.sample()==p);
}

void horizons() {
    for(auto &s:stations)if(s.id>=Trial::sourceAir && s.id<=Trial::toothDrive) {
        ReplayStation trial(s.id);
        unsigned ticks=s.id>=Trial::bearingDrive?900:240;
        for(unsigned i=0;i<ticks;++i) {
            check(!trial.complete());
            trial.advance();
        }
        check(trial.complete() && !trial.key(s.keys.front()));
        auto restored=ReplayStation::restore(s.id,trial.checkpoint());
        check(restored.complete() && restored.sample()==trial.sample());
        auto lines=airDriveLines(s.id,trial.sample());
        for(auto &line:lines)check(!line.empty() && line.size()<=75);
    }
}
}
int main() try {
    finiteFields();
    partitions();
    diffusion();
    restore();
    mills();
    horizons();
    std::cout<<"Air and drive comparisons passed\n";
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
