#include "space_flow.hpp"
#include "basin_site.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("space flow at "+std::to_string(at.line()));
}
void near(double actual,double expected,double tolerance=1.e-12,
          std::source_location at=std::source_location::current()) {
    check(std::abs(actual-expected)<=tolerance,at);
}
SpaceFlow flow(const SpaceFace &f){return SpaceFlow::make({&f,1}).value();}
const SpaceFace box{{1,0,0},{{0,1,0},{0,1.5,0},{0,1.5,.5},{0,1,.5}}};
const SpaceFace wedge{{1,0,0},{{0,1,0},{0,1.5,0},{0,1.5,.5}}};
const SpaceFace other{{1,0,0},{{0,1,0},{0,1.5,.5},{0,1,.5}}};
Liquid water(double kg,double c=12.) {return {kg,kg*c*WaterPool::specificHeat};}
CapacityCurve tank(double floor,double top,double area=1.) {
    Box b{{-area,floor,0},{0,top,1}};
    SpaceRegion tank{b,{1,1,1},SpaceStatus::known,{ConvexSpace::box(b)},{}};
    return CapacityCurve::make({&tank,1}).value();
}
void analytical() {
    const double k=.43*std::sqrt(2*9.81);
    auto ramp=flow(wedge),full=flow(box),split=SpaceFlow::make(std::array{wedge,other}).value();
    check(ramp.sill()==1. && full.sill()==1.);
    for(int i=0;i<=16;++i) {
        double h=i/32.;
        near(ramp.area(1+h),h*h/2);
        near(full.area(1+h),h*.5);
        for(int j=0;j<=i;++j) {
            double d=j/32.,x=h-d;
            // Independent G2 V-notch and rectangular sluice laws for a
            // partial opening. x is free height and d is drowned height.
            double q=k*std::sqrt(x)*(.5*d*d+2./3*d*x+4./15*x*x);
            near(ramp.rate(1+h,1+d),q);
            near(ramp.rate(1+d,1+h),-q);
            near(full.rate(1+h,1+d),.5*k*std::sqrt(x)*(d+2./3*x));
        }
        near(ramp.rate(1+h,0),k*4./15*std::pow(h,2.5));
    }
    near(full.rate(1.25,0)/ramp.rate(1.25,0),5.);
    near(ramp.rate(2,1.5),k*std::sqrt(.5)*.125);
    near(ramp.rate(1.+1.e-13,0),0.,0.);
    check(ramp.rate(1.+1.e-8,0)>0.);
    // Shift and turn the same aperture in the horizontal plane.
    auto rotated=wedge;
    rotated.normal={0,0,-1};
    for(auto &p:rotated.vertices)p={p.z-107,p.y-9.5625,630};
    auto turned=flow(rotated);
    for(int i=0;i<=48;++i)for(int j=0;j<=48;++j) {
        double a=.75+i/32.,b=.75+j/32.;
        near(full.rate(a,b),split.rate(a,b));
        near(turned.rate(a-9.5625,b-9.5625),ramp.rate(a,b));
        near(split.area(a),full.area(a));
        // The higher surface can surpass the opening crown. Integrate
        // y*sqrt(H-y) between the tail and crown in sill coordinates.
        if(a>1.5 && b<=1.5) {
            double H=a-1.,tail=std::max(0.,b-1.);
            auto end=[&](double y) {
                return (2./3*H-.4*(H-y))*std::pow(H-y,1.5);
            };
            near(ramp.rate(a,b),k*(.5*tail*tail*std::sqrt(H-tail)+end(tail)-end(.5)));
        }
    }
    auto lower=box;
    for(auto &p:lower.vertices)p.y-=.75;
    auto pair=SpaceFlow::make(std::array{wedge,lower}).value();
    check(pair.sill()==.25);
    for(double high:{.5,.8125,1.25,1.5,2.})for(double low:{0.,.6,1.,1.25})
        near(pair.rate(high,low),ramp.rate(high,low)+flow(lower).rate(high,low));
}
void finitePools() {
    auto chamber=tank(0,2,4),shaft=tank(0,10.5625,.25);
    auto ramp=flow(wedge);
    Liquid left=water(4000),right{};
    for(double dt:{0.,1./60,1.e6}) {
        check(!ramp.advance(chamber,shaft,left,right,dt));
        check(left.kg==4000 && right.kg==0);
    }
    left=water(6000,30);
    check(ramp.advance(chamber,shaft,left,right,1./60)>0 && right.kg>0);
    near(right.joules/right.kg,30*WaterPool::specificHeat,1.e-9);
    // Very long steps stop at equilibrium, even for unequal capacities.
    check(ramp.advance(chamber,shaft,left,right,1.e6)>0);
    near(left.kg,6000.*16/17,1.e-9);
    near(left.kg+right.kg,6000);
    for(int i=0;i<1000;++i)check(!ramp.advance(chamber,shaft,left,right,1.e6));
    left=water(5000,36);
    right=water(625,9);
    double initialJ=left.joules+right.joules;
    for(int i=0;i<6000;++i) {
        auto before=left.kg;
        double net=ramp.advance(chamber,shaft,left,right,1./60);
        check(net<=0 && left.kg>=before);
        near(before-left.kg,1000*net,1.e-9);
        near(left.kg+right.kg,5625.,1.e-8);
        near(left.joules+right.joules,initialJ,1.e-4);
    }
    near(left.kg,5625.*16/17,1.e-8);
    auto shallow=tank(0,1.5,.25);
    left=water(8000);right=water(374);
    near(ramp.advance(chamber,shallow,left,right,100),.001);
    near(right.kg,375.);
    check(!ramp.advance(chamber,shallow,left,right,1.));
    left=water(4001);right={};
    near(ramp.advance(chamber,shaft,left,right,1.e12),.001);
    near(left.kg,4000.);
    near(right.kg,1.);
    // Filling a non-binary capacity can overshoot by an ulp if the
    // rounded difference is added back to the receiver unchecked.
    auto narrow=tank(0,1.5,1./11);
    left=water(8000);right=water(151./37);
    double total=left.kg+right.kg;
    check(ramp.advance(chamber,narrow,left,right,1.e6)>0);
    check(right.kg<=1000*narrow.capacity());
    near(right.kg,1000*narrow.capacity());
    near(left.kg+right.kg,total);
    auto small=tank(0,3,1./9);
    left=water(2000./9+120./7);right={};
    check(ramp.advance(small,shaft,left,right,1.e6)>0);
    check(left.kg>=1000*small.capacity(ramp.sill()));
    near(left.kg,1000*small.capacity(ramp.sill()));
}
void stability() {
    auto source=tank(0,2),receiver=tank(0,2,4);
    // Exact free discharge for two constant storage areas. The receiver
    // stays below the lip, so the donor ODE is dh/dt = -C h^p.
    for(bool slope:{false,true}) {
        auto channel=flow(slope?wedge:box);
        double exponent=slope?1.5:.5;
        double k=.43*std::sqrt(2*9.81)*(slope?4./15:1./3);
        double exact=std::pow(std::pow(.5,-exponent)+exponent*k*4,-1./exponent);
        double prior=1.;
        for(int hz:{15,30,60,120}) {
            auto left=water(1500);
            Liquid right{};
            for(int i=0;i<hz*4;++i)check(channel.advance(source,receiver,left,right,1./hz)>0);
            double error=std::abs(left.kg/1000-1-exact);
            std::cout<<(slope?"wedge":"box")<<" "<<hz<<" Hz depth error m "<<error<<'\n';
            check(error<prior*.28 && (hz!=60 || error<5.e-6));
            prior=error;
            near(left.kg+right.kg,1500,1.e-8);
        }
    }
}
void smallOpenings() {
    // Two 500 mm cavities. Keep the full web's capacity on the left.
    // Extract the opening at the outlet of the actual accepted cut.
    auto cube=[](Vec p,double d){return Box{p,p+Vec{d,d,d}};};
    for(double d:{.25,.0625,formations::Outcrop::fine}) {
        formations::BasinSite site(Geology{});
        Box left=cube({-107,-9.75,631},.5),right=cube(left.lo+Vec{.5+d,0,0},.5);
        Box web{{left.hi.x,left.lo.y,left.lo.z},{right.lo.x,right.hi.y,right.hi.z}};
        Box tip=cube(web.lo+Vec{0,.25,.25},d);
        for(auto b:{left,right})check(site.carve(site.generation(),b));
        for(int mode=0;mode<=2;++mode) {
            if(mode)check(site.carve(site.generation(),tip,SIZE_MAX,mode==1));
            std::array parts{site.space(left),site.space(web),site.space(right)};
            SpaceGraph graph(parts);
            check(graph.known());
            std::vector<SpaceFace> faces;
            for(auto &link:graph.links)
                if((graph.nodes[link.a].region==2)!=(graph.nodes[link.b].region==2))
                    faces.push_back(link.opening);
            auto f=SpaceFlow::make(faces).value();
            auto a=CapacityCurve::make(std::span(parts).first(2)).value();
            auto b=CapacityCurve::make(std::span(parts).last(1)).value();
            near(f.area(),mode*.5*d*d);
            double h=d*.5;
            double rate=.43*std::sqrt(2*9.81*h)*(mode==2?2./3*d*h:mode*4./15*h*h);
            near(f.rate(tip.lo.y+h,tip.lo.y),rate);
            auto donor=water(1000*a.capacity(tip.lo.y+h));
            Liquid tail{};
            double moved=f.advance(a,b,donor,tail,1./60);
            std::cout<<"web m "<<d<<" mode "<<mode<<" area m2 "<<f.area()
                     <<" rate m3/s "<<rate<<" first kg "<<tail.kg<<'\n';
            check((moved>0)==(mode!=0) && (tail.kg>0)==(mode!=0));
        }
    }
}
void failures() {
    auto bad=box;
    bad.vertices[0].x=.5;
    check(!SpaceFlow::make({&bad,1}));
    bad=box;
    bad.normal={0,1,0};
    check(!SpaceFlow::make({&bad,1}));
    auto channel=flow(box);
    auto a=tank(0,2);
    auto donor=water(1500);
    Liquid receiver{};
    for(double dt:{-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}) {
        try {channel.advance(a,a,donor,receiver,dt);check(false);}
        catch(const std::invalid_argument &) {}
        check(!receiver.kg && donor.kg==1500);
    }
    try {channel.advance(a,a,donor,donor,1);check(false);}
    catch(const std::invalid_argument &) {}
    check(donor.kg==1500);
}
}
int main() {analytical();finitePools();stability();smallOpenings();failures();}
