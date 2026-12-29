#include "strata.hpp"
#include <iostream>
#include <limits>
#include <source_location>

namespace {
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("station check at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1.e-9,at);
}
void reject(auto fn,std::source_location at=std::source_location::current()) {
    try {fn();}
    catch(const std::invalid_argument &) {return;}
    check(false,at);
}

// Explicit physical coordinates. Alternating narrow and wide ends cause
// some triangles to extend several columns beyond their nominal support.
constexpr unsigned nx=8,nz=6,centre=2*nx+2;
constexpr double xs[nz][nx]{
    {-4,-3,-2,-1,0,1,3,5},
    {-4,-3,-2.75,-2.5,-2,-.75,3,5},
    {-4,-3,1.5,2,2.125,2.75,3,5},
    {-4,-3,-2.5,-.125,.125,.5,3,5},
    {-4,-3,-.625,-.5,1,1.25,3,5},
    {-4,-3,-2,-1,0,1,3,5}
};
constexpr double zs[nz]{-3,-2,-1,.25,1.5,3};
Strata::Layout fixture(auto height) {
    Strata::Layout l;
    l.x.assign(xs[0],xs[0]+nx);
    l.z.assign(zs,zs+nz);
    l.bottom=-6;
    l.warp.x=2;l.warp.z=1;l.warp.width=4;
    for(unsigned z=0;z<nz;++z)for(unsigned x=0;x<nx;++x) {
        if(z>=1 && z<=4 && x>=2 && x<=5)l.warp.positions.push_back(xs[z][x]);
        double h=height(xs[z][x],zs[z]);
        l.nodes.push_back({h,h,h,Rock::granite,Rock::granite,1,1});
    }
    return l;
}
void malformed() {
    auto l=fixture([](double,double){return 0.;});
    auto invalid=[&](auto alter) {
        auto copy=l;
        alter(copy.warp);
        reject([&]{Strata trial(copy);});
    };
    invalid([](auto &w){w.width=0;});
    invalid([](auto &w){w.positions.pop_back();});
    invalid([](auto &w){w.x=UINT32_MAX;});
    invalid([](auto &w){w.z=UINT32_MAX;});
    invalid([](auto &w){w.z=0;});
    invalid([](auto &w){w.z=2;});
    invalid([](auto &w){w.x=0;});
    invalid([](auto &w){w.x=4;});
    invalid([](auto &w){w.positions[0]=-3.;});
    invalid([](auto &w){w.positions[7]=3.1;});
    invalid([](auto &w){w.positions[9]=w.positions[8]+pitch*.5;});
    invalid([](auto &w){w.positions[11]=std::numeric_limits<double>::quiet_NaN();});
    invalid([](auto &w){w={};w.reverse=true;});
    invalid([](auto &w){w.diagonals.assign(16,1);});
    invalid([](auto &w){w.reverse=true;w.diagonals.assign(15,1);});
    invalid([](auto &w){w.reverse=true;w.diagonals.assign(16,2);});
}

// Brute force each independently authored triangle. Intersect the plane,
// then use its three oriented projected edges for the containment test.
std::optional<double> first(std::span<const Triangle> faces,Vec eye,Vec dir,double reach) {
    dir=dir*(1/length(dir));
    std::optional<double> best;
    for(auto [a,b,c]:faces) {
        auto n=cross(b-a,c-a);
        double v=dot(n,dir);
        if(std::abs(v)<1.e-13)continue;
        double t=dot(n,a-eye)/v;
        if(t<0 || t>reach || (best && t>=*best))continue;
        Vec p=eye+dir*t;
        auto inside=[&](Vec u,Vec w){return cross(w-u,p-u).y>=-1.e-10;};
        if(inside(a,b) && inside(b,c) && inside(c,a))best=t;
    }
    return best;
}
void contacts(bool reverse,bool alternating=false) {
    auto height=[](double x,double z){return std::sin(1.3*x-.75*z)+.6*std::cos(4*z+x);};
    auto l=fixture(height);
    l.warp.reverse=reverse;
    if(alternating)l.warp.diagonals={0,1,0,1, 1,0,1,0, 0,1,0,1, 1,0,1,0};
    for(unsigned i=0;i<l.nodes.size();++i) {
        l.nodes[i].baseGroup=i+1;
        l.nodes[i].base=i%2?Rock::granite:Rock::clay;
    }
    Strata s(l);
    check(!s.column(5,-1) && !s.column(0,3) && s.column(-4,-3));
    std::vector<Triangle> faces;
    auto actual=s.surface();
    for(unsigned z=0;z<nz;++z)for(unsigned x=0;x<nx;++x) {
        unsigned k=z*nx+x;
        bool patch=z>=1 && z<=4 && x>=2 && x<=5;
        bool mirrored=reverse && patch && (!alternating || (x+z)%2==0);
        check(l.warped(k)==patch);
        check(l.reversed(k)==mirrored);
        check(l.stationX(k)==xs[z][x]);
        auto point=[&](unsigned i,unsigned j) {
            return Vec{xs[j][i],height(xs[j][i],zs[j]),zs[j]};
        };
        if(z+1==nz || x+1==nx)continue;
        auto a=point(x,z),b=point(x+1,z),c=point(x,z+1),d=point(x+1,z+1);
        auto add=[&](Triangle t) {
            faces.push_back(t);
            auto match=[&](auto &f){return f.triangle==t && f.group==k+1 && f.rock==l.nodes[k].base;};
            check(std::count_if(actual.begin(),actual.end(),match)==1);
            auto p=t.a*.25+t.b*.5+t.c*.25;
            auto hit=s.first(p+Vec{0,3,0},{0,-1,0},4).value();
            check(match(hit.face) && s.sample(p-Vec{0,1.e-6,0})==l.nodes[k].base);
        };
        if(mirrored){add({b,c,d});add({b,a,c});}
        else {add({a,c,d});add({a,d,b});}
    }
    check(actual.size()==faces.size());
    double volume=0;
    unsigned rays=0;
    for(auto t:faces) {
        auto [a,b,c]=t;
        double area=.5*cross(b-a,c-a).y;
        check(area>0.);
        volume+=area*((a.y+b.y+c.y)/3-l.bottom);
        for(Vec p:{a,(a+b)*.5,(a+c)*.5}) {
            auto h=s.column(p.x,p.z).value();
            near(h.ground,p.y);
            auto hit=s.first(p+Vec{0,3,0},{0,-1,0},4).value();
            near(hit.metres,3);
            check(s.sample(p+Vec{0,1.e-6,0})==Rock::air);
            check(Geology::solid(s.sample(p-Vec{0,1.e-6,0})));
        }
        Vec target=a*.3+b*.1+c*.6;
        for(Vec eye:{Vec{-5,2,-2.3},Vec{7,1.75,2.2},Vec{1,2.4,-5},Vec{-1,2,5}}) {
            Vec d=target-eye;
            auto expected=first(faces,eye,d,20.).value();
            near(s.first(eye,d,20.).value().metres,expected);
            check(!s.first(eye,d,expected-1.e-6));
            ++rays;
        }
    }
    near(Strata::total(s.retained()).volume,volume);
    std::cout<<faces.size()<<" tilted triangles, "<<rays<<" oblique first contacts\n";
}

// In the six-triangle fan around (1.5,-1), the central X span is
// [-3,2]. Reversing only the two right-hand cells changes the low-Z
// edge from .25 to .5 m and collapses the high-Z edge to one vertex.
constexpr double depth=.75;
double removed(bool reverse) {
    double area=.5*((5+(reverse?.5:.25))*1+(5+(reverse?0:2.375))*1.25);
    return area*depth/3;
}
void edits(bool reverse) {
    auto l=fixture([](double x,double z){return 1.375+.125*x-.25*z;});
    l.warp.reverse=reverse;
    double cut=removed(reverse);
    l.beds={{-6,Rock::granite},{-2,Rock::shale},{1,Rock::sandstone}};
    l.dipX=.125;l.dipZ=-.25;
    Strata s(l);
    auto initial=s.retained();
    constexpr auto granite=unsigned(Rock::granite),shale=unsigned(Rock::shale),
                   sand=unsigned(Rock::sandstone);
    // The original layers extend over a 9 x 6 m rectangle centred at (.5,0).
    near(initial[granite].volume,54*4.0625);
    near(initial[shale].volume,54*3.);
    near(initial[sand].volume,54*.375);
    constexpr Vec p{1.5,1.8125,-1};
    auto before=s.revision();
    check(s.first(p+Vec{0,1,0},{0,-1,0},2).value().knot==centre);
    check(s.dig(before,centre,Strata::floor,depth));
    check(!s.dig(before,centre,Strata::floor,depth));
    auto c=s.column(p.x,p.z).value();
    near(c.ground,p.y-depth);
    check(c.ground==c.soffit && c.soffit==c.crest);
    auto hit=s.first(p+Vec{0,1,0},{0,-1,0},2).value();
    near(hit.metres,1+depth);
    check(hit.face.rock==Rock::shale);
    // At half depth the footprint has shrunk to a quarter area.
    near(s.stock()[shale].volume,cut/8);
    near(s.stock()[sand].volume,cut*7/8);
    auto remaining=s.retained();
    for(unsigned i=1;i<initial.size();++i) {
        near(remaining[i].volume+s.stock()[i].volume,initial[i].volume);
        near(remaining[i].mass+s.stock()[i].mass,initial[i].mass);
    }
    auto &journal=s.journal();
    check(journal.affects(before,l.owner,{Channel::geometry},Box{{1.4,1.2,-1.1},{1.6,2.,-.9}}));
    check(!journal.affects(before,l.owner,{Channel::geometry},Box{{3.,0.,-1.1},{4.,2.,-.9}}));
    auto records=journal.records();
    check(records.size()==1 && records.front().changes.size()==1);
    auto &change=records.front().changes.front();
    for(auto &support:{change.before,change.after}) {
        check(support && support->local.lo.x==-3 && support->local.hi.x==2);
        check(support->local.lo.z==-2 && support->local.hi.z==.25);
    }
    auto bytes=s.checkpoint();
    auto replay=Strata::restore(l,bytes);
    check(replay.checkpoint()==bytes);
    near(replay.stock()[shale].volume,cut/8);
    check(replay.replace(replay.revision()));
    check(replay.column(p.x,p.z).value().ground==p.y);
    near(Strata::total(replay.stock()).volume,0);
    auto other=l;
    other.warp.reverse=!reverse;
    reject([&]{Strata::restore(other,bytes);});
    other.warp.reverse=true;
    other.warp.diagonals.assign(16,reverse);
    other.warp.diagonals[4]=!reverse;
    reject([&]{Strata::restore(other,bytes);});
    other.warp.diagonals.clear();
    other.warp.reverse=reverse;
    other.warp.positions.back()+=pitch;
    reject([&]{Strata::restore(other,bytes);});
    other.warp={};
    reject([&]{Strata::restore(other,bytes);});

    // Moving the collapsed marker beside a real cap would move the cap.
    // The right-hand diagonal switches between the two adjacent rows.
    auto linked=reverse?centre-nx+1:centre+nx+1;
    l.nodes[linked].soffit+=1;
    l.nodes[linked].crest+=2;
    Strata roof(l);
    auto saved=roof.checkpoint();
    check(!roof.dig(roof.revision(),centre,Strata::floor,depth));
    check(roof.checkpoint()==saved);
}
void hollow(bool reverse) {
    auto l=fixture([](double,double){return 1.;});
    l.warp.reverse=reverse;
    Strata flat(l);
    check(flat.dig(flat.revision(),centre,Strata::floor,depth));
    check(!flat.pocket(-2,-1));
    auto pit=flat.pocket(1.5,-1).value();
    near(pit.spill,1);
    near(pit.volume,removed(reverse));
    near(Strata::total(flat.stock()).volume,removed(reverse));

    // The low outlet to the south-east is one diagonal away. Only the
    // mirrored split connects it to the centre below the 3 m rim.
    for(auto &k:l.nodes)k.ground=k.soffit=k.crest=3;
    for(unsigned i:{centre,centre-nx+1,centre-2*nx+1}) {
        auto &k=l.nodes[i];
        k.ground=k.soffit=k.crest=i==centre?.25:1.;
    }
    near(Strata(l).pocket(1.5,-1).value().spill,reverse?1.:3.);
    l.warp.reverse=true;
    l.warp.diagonals.assign(16,!reverse);
    l.warp.diagonals[0]=reverse;
    near(Strata(l).pocket(1.5,-1).value().spill,reverse?1.:3.);
}
} // namespace

int main() {
    malformed();
    for(bool reverse:{false,true}) {
        contacts(reverse);
        edits(reverse);
        hollow(reverse);
    }
    contacts(true,true);
}
