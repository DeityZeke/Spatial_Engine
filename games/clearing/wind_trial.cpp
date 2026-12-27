#include "wind_trial.hpp"
#include <numbers>

namespace clearing {
std::vector<mechanics::Panel> WindTrial::boards(unsigned kit,double z) {
    std::vector<mechanics::Panel> result;
    for(int blade=0;blade<(kit==4?3:4);++blade) {
        double angle=(blade+.5)*std::numbers::pi/2;
        int sign=kit==1?0:kit==3 || (kit==6 && blade%2)?-1:1;
        double pitch=sign*std::numbers::pi/6;
        Vec along{std::cos(angle),std::sin(angle),0};
        Vec across{-along.y*std::cos(pitch),along.x*std::cos(pitch),std::sin(pitch)};
        // Six oak boards per arm. Reuse their outlines for pressure,
        // inertia and rendering. No prescribed torque or target RPM.
        constexpr double widths[]={.086,.123,.152,.17,.18,.154};
        for(int j=0;j<6;++j)
            result.push_back({along*(.105+.07*(j+.5))+Vec{0,0,z},
                                    along*.069,across*widths[j],.012,680,1.25});
    }
    return result;
}
std::vector<mechanics::Panel> WindTrial::vane(double arm,double scale) {
    std::vector<mechanics::Panel> result;
    constexpr double widths[]={.32,.43,.49,.50,.50,.49,.43,.32};
    for(int j=0;j<8;++j) {
        double width=widths[j]*scale;
        result.push_back({{0,.30+(j-3.5)*.05,arm},{0,.049,0},{0,0,width},.008,450,1.25});
    }
    return result;
}
void WindTrial::fit(std::vector<mechanics::Spindle> &mounts,unsigned kit) {
    auto &input=mounts.front(),&output=mounts.back();
    // The shaft ends at the outside of the hub. Leave clearance to the
    // bearing housings and to the table throughout the full sweep.
    input.parts[2]={{0,0,.20},.035,.90,7870};
    input.panels=boards(kit,.60);
    if(kit!=5) {
        // Replace the top 60 mm of stub shaft with a solid stone wheel.
        output.parts[2]={{0,0,-.095},.035,.19,7870};
        output.parts.push_back({{0,0,-.22},.185,.060,2600});
    }
}
Vec WindTrial::ambient() const {
    double a=heading*std::numbers::pi/12;
    return enabled?Vec{std::sin(a)*speed,0,-std::cos(a)*speed}:Vec{};
}
Box WindTrial::barrier() const {
    return {{-.68,.03,.94},{screen==1?0.:.68,1.20,.98}};
}
mechanics::PressureLoad WindTrial::sample(const mechanics::CylinderRig &rig) const {
    auto &input=rig.geometry().front();
    auto state=rig.accepted();
    Rigid frame=input.orientation;
    frame.origin=input.origin;
    frame=frame.compose(Rigid::rotation({0,0,1},state.angle.x));
    auto wind=ambient();
    auto evaluate=[&](const Obstacles *shelter) {
        return mechanics::surfaceLoad(input.panels,frame,{},frame.z*state.speed.x,[&](Vec p){
            return mechanics::Air{exposedWind(wind,p,shelter),1.225};
        });
    };
    if(!screen) return evaluate(nullptr);
    Item obstacle{1,barrier(),0};
    Obstacles shelter({&obstacle,1},{});
    return evaluate(&shelter);
}
void WindTrial::write(records::Writer &w) const {
    w.put(speed+24);w.put(heading+6);w.put(screen);w.put(enabled);
}
WindTrial WindTrial::read(records::Reader &r) {
    auto v=r.get(),h=r.get(),wall=r.get(),on=r.get();
    records::valid(v<=48 && v!=24 && h<=12 && wall<=2 && on<=1);
    return {int(v)-24,int(h)-6,wall,bool(on)};
}
}
