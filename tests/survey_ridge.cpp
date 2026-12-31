#include "terrain.hpp"
#include "survey_ridge.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Ridge=formations::SurveyRidge;
using Bytes=save::Bytes;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("survey ridge "+std::to_string(at.line()));
}
void near(double a,double b,double eps=1.e-8,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)<eps)return;
    std::cerr<<" values "<<a<<", "<<b<<"\n";
    check(false,at);
}
void rejects(auto op) {
    try {op();}catch(const std::invalid_argument &){return;}
    check(false);
}

constexpr double x0=-82.5,z0=645.;
enum class Cut { none,tile,deep };
// The opposite high corners are on the main diagonal. Moving one
// quarter metre away lowers the curved imprint by d^2 at that knot.
double depth(int i,int j,Cut cut) {
    if(cut==Cut::none || std::abs(i)>2 || std::abs(j)>2)return 0.;
    return 1.-(i-j)*(i-j)/16.+(cut==Cut::deep && i==0 && j==0?.625:0.);
}
double expected(double x,double z,Cut cut) {
    double a=(x-x0)*4,b=(z-z0)*4;
    int i=int(std::floor(a)),j=int(std::floor(b));
    double u=a-i,v=b-j;
    return (1.-std::max(u,v))*depth(i,j,cut)+std::min(u,v)*depth(i+1,j+1,cut)
         +std::max(u-v,0.)*depth(i+1,j,cut)+std::max(v-u,0.)*depth(i,j+1,cut);
}
double removed(Cut cut) {
    // An interior station's basis integrates to one grid square.
    double volume=0;
    for(int j=-2;j<=2;++j)for(int i=-2;i<=2;++i)volume+=depth(i,j,cut)/16.;
    return volume;
}

// Compare against the accepted mixed chart itself, including the
// pre-existing tower edit, its clipped wall and the selected apron.
void verify(const Terrain &t,const Ridge &r,Cut cut,bool tilt) {
    auto &original=t.basin()->regions[0];
    for(int j=-1;j<=129;++j)for(int i=-1;i<=81;++i) {
        double x=-86.+i/16.,z=641.+j/16.;
        double old=original.column(x,z)->ground;
        bool inside=i>=0 && i<80 && j>=0 && j<128;
        double h=old-expected(x,z,cut);
        if(inside)near(r.region(z>=z0).column(x,z)->ground,h);
        for(double y:{h+.00001,h-.00001,h-.625,h-2.}) {
            Vec p{x,y,z};
            Rock rock=Rock::air;
            if(y<h) {
                double level=y-(inside && tilt?.125*(x-x0)+.0625*(z-z0):0.);
                for(auto b:original.layout().beds)if(b.base<=level)rock=b.rock;
            }
            check(r.materialAt(t,p)==rock);
            if(!inside || (cut==Cut::none && !tilt))check(t.materialAt(p)==rock);
        }
    }
    // Unrelated owners, the underground bore and the column below the crop.
    for(auto p:{Vec{-96,-7,569},Vec{-96,-6,672},Vec{-96,2,672},Vec{x0,-19,z0},
                Vec{-69,17,648},Vec{472,104,1044},Vec{-96,-12,709}})
        check(r.materialAt(t,p)==t.materialAt(p));
}

// Compare clipped space partitions with independent per-bed stock.
using Pair=std::array<SpaceRegion,2>;
Pair scan(const Ridge &r) {
    Pair out;
    for(unsigned side:{0,1}) {
        double z=z0+(side?0.:-.75);
        Box b{{x0-.75,-18.,z},{x0+.75,30.,z+.75}};
        out[side]=measureSpace(r.region(side),b);
        check(out[side].known());
        near(out[side].capacity().value()+out[side].occupied().value(),54.);
    }
    return out;
}
// One original, unsplit survey volume abuts both imported charts.
// Measure the openings on the two halves of that T-junction and a
// path with endpoints in the original and replacement providers.
void border(const Terrain &t,const Ridge &r) {
    auto &site=*t.basin();
    Box left{{-86.25,-12,644.75},{-86.,15,645.25}};
    std::array<SpaceRegion,3> original,branch;
    original[0]=branch[0]=site.space(left);
    for(unsigned i:{0,1}) {
        double z=644.75+.25*i;
        Box right{{-86.,-12,z},{-85.75,15,z+.25}};
        original[1+i]=site.space(right);
        branch[1+i]=measureSpace(r.region(i),right);
    }
    SpaceGraph host(original),joined(branch);
    check(host.known() && joined.known());
    for(unsigned i:{1,2}) {
        auto opening=joined.aperture(0,i).value();
        check(opening>0);
        near(opening,host.aperture(0,i).value());
    }
    auto path=joined.path({-86.125,14,644.875},{-85.875,14,645.125});
    check(path && path->connected);
}
double ledger(const Ridge &r,const Pair &before,Cut cut) {
    auto now=scan(r);
    SpaceGraph original(before),edited(now);
    check(original.known() && edited.known());
    double enlargement=0;
    for(int i=-2;i<=2;++i)enlargement+=.25*depth(i,0,cut);
    near(edited.aperture(0,1).value()-original.aperture(0,1).value(),enlargement);
    double volume=0,mass=0;
    for(unsigned side:{0,1}) {
        auto &chart=r.region(side);
        auto stock=Strata::total(chart.stock());
        near(now[side].capacity().value()-before[side].capacity().value(),stock.volume);
        near(stock.volume,removed(cut)*.5);
        volume+=stock.volume;mass+=stock.mass;
        for(unsigned k=1;k<chart.stock().size();++k)
            near(before[side].occupied(k).value()-now[side].occupied(k).value(),chart.stock()[k].volume);
    }
    near(volume,removed(cut));
    return mass;
}
void deepen(const Terrain &t,Ridge &r) {
    // Pick inside the southern owner's triangle next to the shared edge.
    Vec eye{x0+.015625,0,z0+.03125};
    auto &s=r.region(1);
    auto &l=s.layout();
    eye.y=s.column(eye.x,eye.z)->ground+3;
    auto ray=s.first(eye,{0,-1,0},4.).value();
    near(ray.metres,3.);
    auto x=l.stationX(ray.knot),z=l.z.at(ray.knot/l.x.size());
    check(x==x0 && z==z0);
    check(r.dig(*t.basin(),x,z,.625));
}
void blocked(const Terrain &t,Ridge r) {
    // Force failure at the last high corner on owner 1, after the
    // complete northern portion of the stamp would have been applied.
    double x=x0+.5,z=z0+.5;
    auto &s=r.region(1);
    auto remaining=s.column(x,z)->ground-s.layout().bottom-.25;
    while(remaining>0.) {
        double d=std::min(remaining,4.);
        check(r.dig(*t.basin(),x,z,d));
        remaining-=d;
    }
    auto prior=r.checkpoint();
    check(!r.imprint(*t.basin()) && r.checkpoint()==prior);
    check(r.region(0).cuts().empty());
}
Bytes splice(const Bytes &a,const Bytes &b) {
    auto first=records::openChecked(a),second=records::openChecked(b);
    records::Writer w;
    for(int i=0;i<2;++i) {
        auto key=first.get();
        check(key==second.get());w.put(key);
    }
    for(int i=0;i<2;++i) {
        auto x=first.take(first.get()),y=second.take(second.get());
        auto part=i?y:x;
        w.put(unsigned(part.size()));
        w.data.insert(w.data.end(),part.begin(),part.end());
    }
    records::seal(w);
    return w.data;
}

Bytes replay(const char *label,const Bytes &initial,bool raised) {
    Walker w{};
    auto t=Terrain::restore(initial,w);
    check(t.checkpoint(w)==initial && t.uplands && t.uplands->crown && t.basin());
    check(t.world().regionSeed()==3701 && t.uplands->crown->placed()==raised);
    auto east=t.uplands->checkpoint();
    auto pristine=*t.basin();
    t.visit(w,45);
    auto point=t.target(w).value().shaped.value().knot;
    auto &base=pristine.regions[0].layout();
    check(base.delta(point)!=0 && base.stationX(point)==x0 && base.z[point/base.x.size()]==z0);
    t.excavate(w);
    check(t.basin()->regions[0].cuts().size()==1);
    auto saved=t.checkpoint(w);
    t=Terrain::restore(saved,w);
    near(t.basin()->regions[0].column(x0,z0)->ground,base.nodes[point].ground-.625);
    std::cout<<label<<" input "<<initial.size()<<" after host cut "<<saved.size();
    double masses[2]{};
    Bytes local;
    for(bool tilt:{false,true}) {
        Ridge branch(*t.basin(),tilt?Ridge::Beds::inclined:Ridge::Beds::original);
        blocked(t,branch);
        auto scan0=scan(branch);
        border(t,branch);
        verify(t,branch,Cut::none,tilt);
        check(branch.imprint(*t.basin()));
        verify(t,branch,Cut::tile,tilt);
        ledger(branch,scan0,Cut::tile);
        auto tile=branch.checkpoint();
        check(!branch.dig(*t.basin(),x0,z0,5.) && !branch.dig(*t.basin(),x0+.1,z0,.5));
        check(!branch.dig(*t.basin(),-86.,z0,.5) && branch.checkpoint()==tile);
        deepen(t,branch);
        local=branch.checkpoint();
        verify(t,branch,Cut::deep,tilt);
        masses[tilt]=ledger(branch,scan0,Cut::deep);
        rejects([&]{Ridge::restore(pristine,local);});
        rejects([&]{Ridge::restore(*t.basin(),splice(local,tile));});
        rejects([&]{Ridge::restore(*t.basin(),splice(tile,local));});
        auto damaged=local;
        damaged.back()^=1;
        rejects([&]{Ridge::restore(*t.basin(),damaged);});
        check(saved==t.checkpoint(w));
        // Replace the parent, then require local readmission. Matching
        // signed inputs recover the exact child records and inventories.
        t=Terrain::restore(saved,w);
        check(branch.materialAt(t,{x0,8,z0})==Rock::unknown && !branch.imprint(*t.basin()));
        auto read=Ridge::restore(*t.basin(),local);
        check(read.checkpoint()==local);
        verify(t,read,Cut::deep,tilt);
        border(t,read);
        near(ledger(read,scan0,Cut::deep),masses[tilt]);
        check(t.checkpoint(w)==saved && t.uplands->checkpoint()==east);
    }
    check(std::abs(masses[0]-masses[1])>.1);
    std::cout<<" local bytes "<<local.size()<<" tile m3 "<<removed(Cut::tile)
             <<" final m3 "<<removed(Cut::deep)<<" original kg "<<masses[0]<<" inclined kg "<<masses[1]<<"\n";
    return local;
}
}

int main(int argc,char **argv) {
    std::cout<<std::unitbuf<<std::setprecision(12);
    check(argc==1 || argc==3);
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    auto control=replay("generated",t.checkpoint(w),false);
    if(argc==3) {
        check(replay("grid",save::read(argv[1]),true)==control);
        check(replay("mesh",save::read(argv[2]),true)==control);
    }
}
