#include "rock_passage.hpp"
#include "basin_site.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace spatial;
using Section=RockPassage::Section;
constexpr Vec origin{-96,19.75,672};
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("opening test at "+std::to_string(at.line()));
}
void near(double a,double b,double tolerance=1.e-9,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)>tolerance)std::cerr<<a<<" against "<<b<<'\n';
    check(std::abs(a-b)<=tolerance,at);
}

// Compare against an intact wall and one with a sloping void and top.
// All three boundaries vary with Z. The outer rim is beyond the cut.
constexpr std::array bases{-3.,.5,1.,1.625,1.875,3.,4.125};
constexpr std::array rocks{Rock::granite,Rock::clay,Rock::sandstone,Rock::shale,
                           Rock::limestone,Rock::coal,Rock::copper};
std::array<double,3> levels(double z,bool hollow) {
    if(!hollow)return {8,8,8};
    return {.65+.15*z,1.5+.12*z,3.5-.33*z};
}
Strata wall(bool east,bool hollow) {
    Strata::Layout s;
    s.owner=east?101:100;
    s.bottom=origin.y+bases.front();
    s.openZ=east?1:2;
    for(auto x:{-6.,-1.5,-.5,.25,.75,2.,6.})s.x.push_back(origin.x+x);
    for(double z:{-4.,-3.,-1.2,-.25,0.,.625,1.75,3.,4.}) {
        if(east?z<0:z>0)continue;
        s.z.push_back(origin.z+z);
        for(auto x:s.x) {
            auto [f,b,t]=levels(z,hollow && std::abs(z)<4 && std::abs(x-origin.x)<6);
            s.nodes.push_back({origin.y+f,origin.y+b,origin.y+t,Rock::soil,Rock::soil});
        }
    }
    for(unsigned j=0;j<bases.size();++j)s.beds.push_back({origin.y+bases[j],rocks[j]});
    return Strata(std::move(s));
}

void inclined() {
    const RockPassage p{origin,18,1,Section::shoulder(3,6,1.5,5),
                       Section::shoulder(1.5,4,1,2),.5,.75,.25};
    near(p.cutArea(),11.);
    near(p.spillHeight(),origin.y+.375);
    near(p.cutVolumeBelow(origin.y+.375),0.);
    // At the middle height only half the width can fill. Its section
    // is a triangle of width 1.5 and height 0.375. The web is 2 m deep.
    near(p.cutVolumeBelow(origin.y+.75),.5625);
    near(p.cutVolumeBelow(origin.y+1.125),2.25);
    near(p.cutVolumeBelow(origin.y+3),13.5);
    near(p.cutVolumeBelow(origin.y+6),22.);
    auto a=wall(false,false),b=wall(true,false);
    near(Strata::total(p.removed(a,true)).volume,7.);
    near(Strata::total(p.removed(b,true)).volume,15.);
    // A coherent upper tube adds 22 m³ of void to the two original
    // galleries. Their own volumes cannot change when the sill tilts.
    auto level=p;
    level.offset=level.sill=level.grade=0;
    near(Strata::total(p.removed(a,false)).volume,Strata::total(level.removed(a,false)).volume);
    near(Strata::total(p.removed(b,false)).volume,Strata::total(level.removed(b,false)).volume);
    auto ray=[&](Vec eye,Vec d,bool open=true) {
        return p.first(origin+eye,d,10,open,[](Vec){return true;});
    };
    for(double sign:{-1.,1.}) {
        // From both ends the closed face is four metres away. After
        // cutting, this line stays clear through both accounting edges.
        Vec eye{sign*5,2,.5},forward{-sign,0,0};
        near(ray(eye,forward,false).value(),4.);
        check(!ray(eye,forward));
        near(ray({eye.x,.5,.5},forward).value(),4.);
        check(!ray({eye.x,.5,-.75},forward));
    }
    Vec floor=origin+Vec{0,1,1.5};
    near(p.floorAt(floor),floor.y);
    near(p.clearance(floor,true),3.5);
    check(p.inside(floor,true) && !p.inside(floor,false));
    check(!p.inside(floor-Vec{0,pitch,0},true));
    check(!p.inside(floor+Vec{0,3.5,0},true));
    near(ray({0,2,1.5},{0,1,0}).value(),2.5);
    near(ray({0,2,1.5},{0,-1,0}).value(),1.);
    // Horizontal ray strikes the rising floor. A parallel ray reaches
    // the far side of the offset opening instead.
    near(ray({0,.875,.5},{0,0,1}).value(),.5);
    near(ray({0,.875,.5},{0,.25,1}).value(),1.5*std::hypot(1.,.25));
}

struct Tool {
    unsigned shape;
    double w,h,r;
    // Independent reconstruction of the straight or five tangent
    // shoulders in the section frame, without the computed plane list.
    double height(double z) const {
        double u=std::abs(z)-(w-r);
        if(shape==2)return h-std::max(0.,u);
        double q=h;
        for(int i=0;i<5;++i) {
            double a=(.5+i)*std::numbers::pi/10.;
            q=std::min(q,h-r+(r-u*std::cos(a))/std::sin(a));
        }
        return q;
    }
};
// Independent midpoint quadrature across each side of the seam. Integrate
// exact vertical intervals at the samples instead of clipping triangles.
void compare(Tool t,double offset,double grade,bool hollow,double sill=.75) {
    const RockPassage p{origin,18,1,Section::shoulder(3,6,1.5,5),
                        Section::shoulder(t.w,t.h,t.r,t.shape),offset,sill,grade};
    double area=0;
    std::array<double,bases.size()> below{};
    for(bool east:{false,true}) {
        auto region=wall(east,hollow);
        auto before=region.checkpoint();
        auto cut=p.removed(region,true);
        check(before==region.checkpoint());
        std::array<double,bases.size()> stock{};
        double start=east?0:offset-t.w,end=east?offset+t.w:0;
        constexpr int steps=32768;
        double dz=(end-start)/steps;
        for(int i=0;i<steps;++i) {
            double z=start+(i+.5)*dz;
            auto [f,b,c]=levels(z,hollow);
            double low=sill+grade*(z-offset),roof=low+t.height(z-offset);
            area+=dz*(roof-low);
            for(unsigned j=0;j<bases.size();++j) {
                below[j]+=2*dz*std::max(0.,std::min(roof,bases[j])-low);
                double y=std::max(low,bases[j]);
                double top=j+1==bases.size()?roof:std::min(roof,bases[j+1]);
                stock[j]+=2*dz*(std::max(0.,std::min(top,f)-y)+
                    std::max(0.,std::min(top,c)-std::max(y,b)));
            }
        }
        for(unsigned j=0;j<stock.size();++j) {
            auto got=cut[unsigned(rocks[j])];
            auto expected=Geology::inventory(rocks[j],stock[j]);
            near(got.volume,stock[j],1.e-7);
            near(got.mass,expected.mass,.0004);
            near(got.capacity,expected.capacity,.5);
            near(got.energy,expected.energy,6.);
        }
    }
    near(p.cutArea(),area,1.e-7);
    for(unsigned j=0;j<below.size();++j)near(p.cutVolumeBelow(origin.y+bases[j]),below[j],1.e-7);
}

void districtSweep() {
    using formations::BasinCut;
    Geology g;
    formations::BasinSite site(g);
    // District from a d100611 SRV5 survey. One floor edit in each
    // half and the original, fixed passage open.
    save::Bytes old{
        1,0,0,0,2,0,0,0,0,0,0,0,1,0,0,0,44,0,0,0,
        71,69,79,50,1,0,0,0,35,55,126,153,2,0,0,0,0,0,0,0,
        1,0,0,0,111,52,0,0,0,0,0,0,0,0,0,0,0,81,37,192,
        176,178,238,72,44,0,0,0,71,69,79,50,1,0,0,0,92,43,120,116,
        2,0,0,0,0,0,0,0,1,0,0,0,231,7,0,0,0,0,0,0,
        0,0,0,0,0,75,37,192,205,183,0,144,62,252,30,238,
    };
    auto prior=formations::BasinSite::restore(g,old,true);
    check(prior.legacy() && prior.open() && prior.checkpoint()==old);
    check(prior.toggle({},{}));
    check(!prior.excavate(prior.generation(),{10,14,3,4,true}));
    check(prior.excavate(prior.generation(),{}));
    const auto initial=site.checkpoint();
    check(!site.excavate(site.generation()+1,{}) && !site.excavate(site.generation(),{6,8,0,8}));
    check(initial==site.checkpoint());
    for(unsigned bad:{BasinCut{}.code() | (1u<<19),0u}) {
        try {BasinCut::decode(bad);check(false);} catch(const std::invalid_argument &) {}
    }
    unsigned count=0;
    double gap=1.e6,minArea=1.e6,maxArea=0,maxError=0;
    BasinCut tightest{};
    // Independent area from the tangent triangle pairs for a unit
    // quarter arc, or a single right triangle at each straight corner.
    constexpr double pi=std::numbers::pi;
    double quarter=2*std::tan(pi/40)+4*std::tan(pi/20);
    for(int width=6;width<=16;++width)for(int height=8;height<=16;++height)
    for(int shift=-8;shift<=8;++shift)for(int lip=0;lip<=4;++lip)for(bool round:{false,true}) {
        BasinCut c{width,height,lip,shift,round};
        if(!c.valid())continue;
        check(BasinCut::decode(c.code())==c && site.excavate(site.generation(),c));
        auto &p=site.passage;
        double w=width*.125,h=height*.25,r=std::min(1.,w);
        double area=2*w*h-r*r*(round?2*(1.-quarter):1.);
        near(p.cutArea(),area);
        near(p.cutVolumeBelow(6.),2*area);
        double delta=std::abs(c.grade())*w;
        near(p.spillHeight(),c.sill()-delta);
        near(p.cutVolumeBelow(c.sill()-delta),0.);
        // The plane through the centre of the sill bounds a triangular
        // wedge. At the high lip the wet cross section spans the width.
        near(p.cutVolumeBelow(c.sill()),w*delta);
        near(p.cutVolumeBelow(c.sill()+delta),4*w*delta);
        double volume=site.receipt().volume;
        near(volume,2*area);
        maxError=std::max(maxError,std::abs(volume-2*area));
        minArea=std::min(minArea,area);
        maxArea=std::max(maxArea,area);
        // Between any two section corners the cut is linear. The bore
        // roof is concave, so the least separation is at an endpoint.
        auto inspect=[&](double z) {
            if(std::abs(z)>w)return;
            double d=p.bore.roof(z+c.offset())-p.cut.roof(z)-c.sill()-c.grade()*z;
            check(d>0.);
            if(d<gap) {gap=d;tightest=c;}
        };
        inspect(0);
        for(double sign:{1.,-1.}) {
            inspect(w*sign);
            for(auto a:p.cut.limits)for(auto b:p.cut.limits)if(a.slope<b.slope)
                inspect(sign*(b.intercept-a.intercept)/(a.slope-b.slope));
        }
        check(site.toggle({},{}));
        ++count;
    }
    check(count==15210 && gap>.75);
    // Also check the worst profile's material splits and fill levels
    // against the independent interval integration.
    double w=tightest.width*.125;
    compare({tightest.round?5u:2u,w,tightest.height*.25,std::min(1.,w)},
            tightest.offset(),tightest.grade(),false,tightest.sill());
    std::cout<<"openings "<<count<<" area_m2 "<<minArea<<".."<<maxArea
             <<" min_roof_gap_m "<<gap<<" max_stock_error_m3 "<<maxError<<'\n';
}
}
int main() {
    inclined();
    for(Tool t:{Tool{2,.75,2,.5},Tool{5,2,4,.75}})
        for(double offset:{-.625,0.,.5})
            for(double grade:{-.25,0.,.25})
                for(bool hollow:{false,true})compare(t,offset,grade,hollow);
    districtSweep();
}
