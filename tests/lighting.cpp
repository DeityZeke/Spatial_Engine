#include "lighting.hpp"
#include <limits>

using namespace spatial;
static void require(bool value) {
    if(!value) throw std::runtime_error("Direct lighting check failed");
}
int main() {
    auto clear=[](Vec,Vec){return false;};
    constexpr Vec up{0,1,0};
    PointLight a{-4,2,-8,4,1,2,3,10};
    auto off=a;
    off.red=off.green=off.blue=0;
    off.id=11;
    LightField field({a,off});
    auto s=field.sample({-4,0,-8},up,clear);
    require(field.active()==1 && s.candidates==1 && s.shadows==1 && s.contributing==1);
    require(std::abs(s.rgb.x-.75*.75/4.3)<1e-12 && s.rgb.y==2*s.rgb.x);
    require(!field.sample({-4,-2,-8},up,clear).shadows);
    require(!field.sample({-4,3,-8},up,clear).shadows);
    require(!LightField({off}).sample({},up,clear).candidates);
    require(!LightField({}).active());
    // A sliding opaque panel intercepts the same receiver-to-source segment.
    auto door=[&](double x) {
        return field.sample({-4,0,-10},up,[&](Vec p,Vec light) {
            auto hit=p+(light-p)*((-9-p.z)/(light.z-p.z));
            return Box{{x,0,-9.1},{x+1,2,-8.9}}.contains(hit);
        });
    };
    require(door(-4.5).shadows==1 && !door(-4.5).contributing && door(-6).contributing==1);
    std::vector<PointLight> weak;
    for(unsigned i=0;i<5000;++i) weak.push_back({-4,2,-8,4,.0002f,0,0,i});
    s=LightField(weak).sample({-4,0,-8},up,clear);
    require(s.contributing==5000 && std::abs(s.rgb.x-.75*.75/4.3)<1e-7);
    for(unsigned i=0;i<weak.size();++i) {
        weak[i].x=float(i%100)-50.5f;
        weak[i].z=float(i/100)-24;
        weak[i].radius=2.5f+i%10;
    }
    LightField mixed(std::move(weak));
    for(int x=-60;x<=60;x+=4) for(double dx:{-.0001,0.,.0001}) {
        Vec p{x+dx,0,x*.5};
        auto full=mixed.sample(p,up,clear,true),local=mixed.sample(p,up,clear);
        require(full.rgb==local.rgb && full.shadows==local.shadows && full.contributing==local.contributing);
    }
    auto invalid=[](std::vector<PointLight> v) {
        try { LightField trial(std::move(v)); }
        catch(const std::invalid_argument &) {return true;}
        catch(const std::length_error &) {return true;}
        return false;
    };
    require(invalid({a,a}) && invalid({off,a}));
    a.red=-1;
    require(invalid({a}));
    a.red=1;
    a.radius=100000;
    require(invalid({a}));
    a.radius=std::numeric_limits<float>::quiet_NaN();
    require(invalid({a}));
}
