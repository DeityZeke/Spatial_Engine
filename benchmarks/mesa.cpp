#include "../examples/formation.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>

namespace {
using namespace formations;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("split mesa control changed at line "+std::to_string(at.line()));
}

// Split the two terms of seed zero's foreground Knob for the experiment.
// Check their maximum against the actual recipe at every corner used.
struct Faces { double wall,skirt; };
Faces foreground(double x,double z) {
    using basin_detail::ease;
    double b=z+6,a=x-7-.32*b;
    double r=std::max({std::abs(a),std::abs(.55*a+.88*b),std::abs(.58*a-.81*b)});
    double crown=7.4-.13*b-.32*a-1.4*ease(.53,1.11,(a-.43*b)/3.1);
    return {crown*ease(-1.22,.86,3.1-r)-.82*ease(.49,1.,r/3.1),
            .31*7.4*ease(-3.,.3,3.1-r)};
}

// Check that the transect has one resolved crossing at 1/64 m spacing,
// then bisect that bracket and reject steps that skip the target height.
template<class F> double zero(F f) {
    double lo=-13,hi=-6;
    check(f(lo)<0 && f(hi)>0);
    bool crossed=false;
    for(int j=-13*64+1;j<=-6*64;++j) {
        double z=j/64.;
        if(f(z)<0)check(!crossed);
        else if(!crossed) {
            crossed=true;
            lo=z-1./64;hi=z;
        }
    }
    for(unsigned i=0;i<48;++i) {
        double mid=(lo+hi)*.5;
        if(f(mid)<0)lo=mid;else hi=mid;
    }
    check(std::abs(f(hi))<1.e-9);
    return hi;
}

struct Stats {
    double lo=1e30,hi=-1e30,sum2=0,previous=0,variation=0;
    void add(double x) {
        if(lo<=hi)variation+=std::abs(x-previous);
        previous=x;
        lo=std::min(lo,x);
        hi=std::max(hi,x);
        sum2+=x*x;
    }
    void write(unsigned count) const {
        std::cout<<','<<std::sqrt(sum2/count)<<','<<std::max(std::abs(lo),std::abs(hi))<<','<<hi-lo<<','<<variation;
    }
};
struct Line {const char *name; double left,right; bool tower;};
struct Plane {const char *name; double base; bool bed;};

void profile(Recipe key,const Strata &chart,Line line,Plane plane) {
    const auto &l=chart.layout();
    const auto nx=l.x.size();
    auto y=[&](double x,double z){return plane.base+(plane.bed?l.dipX*x+l.dipZ*z:0.);};
    Stats live,flipped,split,shift;
    constexpr unsigned count=257;
    for(unsigned k=0;k<count;++k) {
        double x=std::lerp(line.left,line.right,double(k)/(count-1));
        double z=zero([&](double t){return rollingLand(key,x,t)-y(x,t);});
        double h=y(x,z);
        auto vertical=chart.first({x,20,z},{0,-1,0},28).value();
        double top=20-vertical.metres;
        check(std::abs(top-chart.column(x,z).value().ground)<1.e-9);
        live.add(top-h);
        Vec tangent{0,plane.bed?l.dipZ:0.,1};
        auto front=chart.first({x,y(x,-13),-13},tangent,8).value();
        double contact=-13+front.metres/spatial::length(tangent);
        check(std::abs(chart.column(x,contact).value().ground-y(x,contact))<1.e-9);
        if(plane.bed) {
            double b=y(x,contact);
            check(chart.sample({x,b-1.e-6,contact})==Rock::sandstone);
            check(chart.rockAt({x,b+1.e-6,contact},Rock::unknown)==Rock::limestone);
        }
        shift.add(contact-z);

        auto interval=[](const auto &axis,double v) {
            return size_t(std::upper_bound(axis.begin(),axis.end(),v)-axis.begin()-1);
        };
        auto i=interval(l.x,x),j=interval(l.z,z);
        double u=(x-l.x[i])/(l.x[i+1]-l.x[i]),v=(z-l.z[j])/(l.z[j+1]-l.z[j]);
        auto at=[&](auto height,bool flip) {
            double t=flip?1-u:u;
            int left=flip?1:0,right=1-left;
            double third=t>v?height(right,0):height(left,1);
            return height(left,0)*(1-std::max(t,v))+height(right,1)*std::min(t,v)+third*std::abs(t-v);
        };
        auto knot=[&](int a,int b){return l.nodes[(j+b)*nx+i+a].ground;};
        check(std::abs(at(knot,false)-top)<1.e-9);
        flipped.add(at(knot,true)-h);
        if(line.tower) {
            auto source=foreground(x,z);
            check(std::abs(std::max(source.wall,source.skirt)-h)<1.e-9);
            auto component=[&](double Faces::*member) {
                return at([&](int a,int b) {
                    double X=l.x[i+a],Z=l.z[j+b];
                    auto f=foreground(X,Z);
                    check(std::abs(std::max(f.wall,f.skirt)-rollingLand(key,X,Z))<1.e-10);
                    check(std::round(std::max(f.wall,f.skirt)*1024.)/1024.==knot(a,b));
                    return std::round((f.*member)*1024.)/1024.;
                },false);
            };
            // Keep the grid, pitch and diagonal. Change only when we
            // intersect the sloping planes of the two components.
            split.add(std::max(component(&Faces::wall),component(&Faces::skirt))-h);
        }
    }
    std::cout<<line.name<<','<<plane.name<<','<<48./(nx-1)<<','<<count;
    live.write(count);
    flipped.write(count);
    if(line.tower)split.write(count);else std::cout<<",,,,";
    shift.write(count);
    std::cout<<'\n';
}
} // namespace

int main() {
    std::cout<<std::setprecision(10)<<"site,plane,pitch_m,rays_per_direction";
    for(auto field:{"live_y","flip_y","split_y","live_z"})
        for(auto metric:{"rms","max_abs","range","variation"})std::cout<<','<<field<<'_'<<metric<<"_m";
    std::cout<<'\n';
    for(auto mode:{RidgeMode::coarse,RidgeMode::refined}) {
        Recipe key{Recipe::mesa,mode,0,0,0,1};
        auto layouts=tiles(key);
        Strata chart(std::move(layouts[0]));
        double base=0;
        for(auto b:chart.layout().beds)if(b.rock==Rock::limestone && b.base>0){base=b.base;break;}
        check(base==2.45);
        for(Line line: {Line{"west_face",4.,5.75,true},Line{"east_face",6.75,8.5,true},
                        Line{"mesa",-5.,-2.,false}})
            for(Plane plane:{Plane{"foot",2.25,false},Plane{"wall",4.,false},Plane{"limestone",base,true}})
                profile(key,chart,line,plane);
    }
}
