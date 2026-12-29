#include "../examples/ridge.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using namespace formations;
using std::numbers::pi;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("ridge check at "+std::to_string(loc.line()));
}
// Direct plane constraints for the seed-0 crest. Avoid the recipe's
// plane-intersection code, station arrays and longitudinal loft.
double middle(double u) {
    constexpr double r=.625;
    double a=std::abs(u);
    if(a<=r) {
        double h=1.;
        for(int i=0;i<5;++i) {
            double theta=(i+.5)*pi/10;
            h=std::min(h,(1.-a/r*std::cos(theta))/std::sin(theta));
        }
        return 6.*(.56+.44*h);
    }
    if(a<r+.4)return 6.*std::lerp(.56+.44*std::tan(pi/40),.24,(a-r)/.4);
    if(a<r+1.3)return 6.*std::lerp(.24,.10,(a-r-.4)/.9);
    return .6*std::max(0.,(4.-a)/(4.-r-1.3));
}
double volume() {
    // Tangent triangles of a unit quarter-round. Integrate both flanks
    // by trapezoids. The 18 m straight plus two 7 m tapers contribute
    // 25 m of full section. The diagonal correction on each rising bay
    // cancels that on its descending mate, since all bays have width 1.
    double cap=2*std::tan(pi/40)+4*std::tan(pi/20);
    double end=.56+.44*std::tan(pi/40);
    double half=.625*(.56+.44*cap)+.2*(end+.24)+.45*(.24+.10)+(4.-.625-1.3)*.05;
    return 2*half*6*25;
}
void crest() {
    Strata fin(ridge(RidgeMode::aligned,0,0,0));
    for(int i=-420;i<=420;++i) {
        double u=i*.01,y=middle(u);
        auto hit=fin.first({u,10.,.3125},{0,-1,0},11.);
        check(hit && std::abs((10-hit->metres)-y)<1.e-10);
        check(fin.sample({u,y-.000001,.3125})==Rock::sandstone &&
              fin.sample({u,y+.000001,.3125})==Rock::air);
    }
    double initial=Strata::total(fin.retained()).volume;
    check(std::abs(initial-48*48*8-volume())<1.e-7);
    auto top=fin.first({0,8,0},{0,-1,0},4).value();
    check(fin.dig(fin.revision(),top.knot,top.face.part));
    check(fin.column(0,0)->ground==5.375);
    check(std::abs(initial-Strata::total(fin.retained()).volume-Strata::total(fin.stock()).volume)<1.e-7);
    auto reloaded=Strata::restore(ridge(RidgeMode::aligned,0,0,0),fin.checkpoint());
    check(reloaded.checkpoint()==fin.checkpoint() && reloaded.replace(reloaded.revision()));
    check(reloaded.column(0,0)->ground==6 && Strata::total(reloaded.stock()).volume==0);
}
void sweeps() {
    unsigned noisy=0;
    double worst=0.,refined=0.;
    for(int degrees:{0,15,30,45,90})for(double shift:{0.,.25,.5,.75}) {
        double angle=degrees*pi/180,s=std::sin(angle),c=std::cos(angle);
        for(auto mode:{RidgeMode::coarse,RidgeMode::refined,RidgeMode::aligned}) {
            Strata chart(ridge(mode,angle,shift,0));
            for(auto axis:{&chart.layout().x,&chart.layout().z}) {
                check(axis->front()==-24 && axis->back()==24 && axis->size()<256);
                check(std::binary_search(axis->begin(),axis->end(),0.));
            }
            double lo=6.,hi=0.;
            for(int j=-256;j<=256;++j) {
                double v=j/32.;
                double x=c*shift+s*v,z=c*v-s*shift;
                auto q=mode==RidgeMode::aligned?chart.column(0,v):chart.column(x,z);
                check(q && q->ground<=6.+1.e-10);
                lo=std::min(lo,q->ground);
                hi=std::max(hi,q->ground);
            }
            if(mode==RidgeMode::aligned)check(lo==6. && hi==6.);
            else if(mode==RidgeMode::coarse) {
                if(degrees==0 || degrees==90)check(hi-lo<1.e-10);
                if(hi-lo>.1)++noisy;
                worst=std::max(worst,hi-lo);
            } else refined=std::max(refined,hi-lo);
        }
    }
    check(noisy>=6 && worst>.5 && refined<.25*worst);
    std::cout<<"seed 0 excess_m3 "<<volume()<<" coarse_range_m "<<worst
             <<" refined_range_m "<<refined<<" noisy_poses "<<noisy<<"/20\n";
}
void diagonal() {
    // On the +45° axis the crest follows the retained diagonal. On
    // the reflected axis the same two heights lie across it. Volume
    // alone misses this change, even with perfectly balanced inventory.
    Strata along(ridge(RidgeMode::coarse,pi/4,0,0));
    Strata across(ridge(RidgeMode::coarse,-pi/4,0,0));
    check(std::abs(Strata::total(along.retained()).volume-
                   Strata::total(across.retained()).volume)<1.e-7);
    check(along.column(.5,.5)->ground==6.);
    check(across.column(0.,0.)->ground==6.);
    double hollow=across.column(-.5,.5)->ground;
    check(hollow<3.2 && std::abs(hollow-middle(std::sqrt(.5)))<1.e-10);
}
}
int main() {
    crest();
    sweeps();
    diagonal();
    for(unsigned seed:{0,1,2}) {
        Strata local(ridge(RidgeMode::aligned,pi/6,.5,seed));
        check(local.checkpoint()==Strata(ridge(RidgeMode::aligned,0,0,seed+3)).checkpoint());
        for(int x=-41;x<=41;++x)for(int z=-164;z<=164;++z) {
            double u=x*.1,v=z*.1;
            check(std::abs(local.column(u,v)->ground-ridgeHeight(u,v,seed))<1.e-10);
        }
    }
    check(ridgeHeight(0.,2.,1)<ridgeHeight(0.,0.,1));
    check(ridgeHeight(0.,0.,2)<ridgeHeight(0.,7.,2));
    try {ridge(RidgeMode::aligned,0.,4.5,0);check(false);}catch(const std::invalid_argument &) {}
}
