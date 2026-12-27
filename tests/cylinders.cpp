#include "cylinder_contact.hpp"
#include "cylinder_distance.hpp"
#include <numbers>
using namespace spatial;
using namespace spatial::mechanics;

namespace {
void check(bool ok) {if(!ok) throw std::runtime_error("cylinder control failed");}
void near(double a,double b) {check(std::abs(a-b)<1e-10);}
void reject(auto f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
}
int main() {
    {
        Spindle input{},out{};
        input.parts.push_back({{},.02,.1,7800});
        out=input;
        out.origin={2,0,0};
        auto base=CylinderRig({input,out}).inertias();
        OrbitWheel wheel{.32,.17,.09,2600};
        out.wheel=wheel;
        CylinderRig rig({input,out});
        double mass=std::numbers::pi*.17*.17*.09*2600;
        for(double rate:{-3.,2.}) {
            double roll=rate*.32/.17;
            double kinetic=.5*mass*(std::pow(rate*.32,2)+
                rate*rate*(3*.17*.17+.09*.09)/12+.5*.17*.17*roll*roll);
            near(.5*(rig.inertias().z-base.z)*rate*rate,kinetic);
            // Follow one material point at the bottom through a small
            // step in either direction. Its instantaneous velocity is zero.
            for(double a:{-.7,0.,2.6}) {
                auto pose=wheel.pose(a);
                near(length(pose.origin),.32);
                near(pose.origin.z,0);
                near(dot(pose.z,pose.origin),.32);
                auto tread=pose.localDirection({0,0,.17});
                double h=1e-5;
                Vec delta=wheel.pose(a+h*rate).point(tread)-wheel.pose(a-h*rate).point(tread);
                check(length(delta)/(2*h)<1e-8);
            }
        }
        auto bytes=rig.checkpoint();
        out.wheel->width+=.01;
        reject([&]{CylinderRig::restore({input,out},bytes);});
        reject([&]{CylinderRig({out,input});});
        out.wheel->radius=0;
        reject([&]{CylinderRig({input,out});});
        out.wheel=wheel;
        out.wheel->orbit=.01;
        reject([&]{CylinderRig({input,out});});
    }
    {
        // One crossing in the initial pose. The other three input dowels
        // balance the tensor. A 2 um clearance matches the solver skin.
        Spindle input{},output{};
        for(Vec p:{Vec{0,.1,.1},{.1,0,.1},{0,-.1,.1},{-.1,0,.1}})
            input.parts.push_back({p,.02,.06,680});
        output.origin={0,.1,0};
        output.orientation={{},{1,0,0},{0,0,1},{0,-1,0}};
        output.parts.push_back({{.040002,.1,0},.02,.06,680});
        Carrier head{.01,{}};
        CylinderRig rig({input,output},head);
        // At contact the signed row is (.1,-.1,-.1). The impulse
        // cancels relative approach with the three inverse inertias.
        auto I=rig.inertias();
        double dt=1e-5;
        double transfer=dt/I.x/(1/I.x+1/I.y+1/I.z);
        rig.advance({{-1,0,0}},dt);
        auto q=rig.last();
        auto s=rig.accepted();
        check(q.pushes==1);
        check(std::abs(q.reaction.x-transfer)<1e-9);
        near(q.reaction.y,q.reaction.z);
        near(I.y*s.speed.y,I.z*s.speed.z);
        near(s.residual(I),0);
        check(q.contactWork.x<0 && q.contactWork.y>0 && q.contactWork.z>0);
        auto data=rig.checkpoint();
        reject([&]{CylinderRig::restore({input,output},data,Carrier{1,{}});});
        reject([&]{rig.advance({{1,0,0},0,0,0,0,true},dt);});
        reject([&]{rig.advance({{1,0,0}},.02,1e-10);});
        check(data==rig.checkpoint());
        auto bad=input;
        bad.parts.pop_back();
        reject([&]{CylinderRig unsupported({bad,output},head);});
        rig.stopBearings(true,true);
        check(rig.accepted().speed.z==s.speed.z);
        near(rig.accepted().residual(I),0);
        CylinderRig steering({input,output},head);
        steering.advance({{0,1,0},0,0,0,0,true},dt);
        auto v=steering.accepted().speed;
        check(v.x==0 && v.y>0 && v.z<0);
        near(I.y*v.y-I.z*v.z,dt);
        near(steering.last().contactWork.x,0);
    }
    {
        // One square metre normal to a 4 m/s stream, 2 m off centre.
        Panel sheet{{2,0,0},{1,0,0},{0,1,0},.02,500,1};
        auto face=std::span(&sheet,1);
        auto flow=[](Vec){return Air{{0,0,4},1};};
        near(sheet.axialInertia(),10*(4+1./6));
        auto q=surfaceLoad(face,{},{},{},flow);
        near(q.area,1);
        near(q.meanSpeed,4);
        near(q.force.z,8);
        near(q.moment.y,-16);
        near(q.relativeLoss,32);
        std::swap(sheet.span,sheet.chord);
        near(surfaceLoad(face,{},{},{},flow).moment.y,-16);
        near(length(surfaceLoad(face,{},{0,0,4},{},flow).force),0);
        near(length(surfaceLoad(face,{},{},{0,-2,0},flow).force),0);
        auto drag=surfaceLoad(face,{},{},{0,-2,0},[](Vec){return Air{{},1};});
        near(drag.moment.y,16);
        near(drag.relativeLoss,-drag.moment.y*(-2));
        auto pose=Rigid::rotation({0,1,0},std::numbers::pi/2);
        pose.origin={3,1,2};
        auto rotated=surfaceLoad(face,pose,{},{},[](Vec p){
            near(length(p-Vec{3,1,0}),0);
            return Air{{4,0,0},1};
        });
        near(rotated.force.x,8);
        near(rotated.moment.y,-16);
        reject([&]{surfaceLoad(face,{},{},{},[](Vec){return Air{{},-1};});});
        sheet.span.x=1;
        reject([&]{surfaceLoad(face,{},{},{},flow);});
        reject([&]{sheet.axialInertia();});
    }
    // Two tangent masses, each one kilogram, offset on opposite sides of
    // the bearings. Equal normal arms imply equal and opposite speeds.
    constexpr double r=.025,density=1/(std::numbers::pi*r*r*.1);
    Spindle a{{0,0,0},{{{0,.1,0},r,.1,density}}};
    Spindle b{{2*r,.2,0},{{{0,-.1,0},r,.1,density}}};
    constexpr double inertia=.01+.5*r*r,h=.0001;
    RotaryDrive drive{{-1,0,0}};
    CylinderRig rig({a,b});
    near(rig.inertias().x,inertia);
    rig.advance(drive,h);
    auto s=rig.accepted();
    near(s.speed.x,-.5*h/inertia);
    near(s.speed.z,.5*h/inertia);
    near(rig.last().reaction.x,h*.5);
    near(rig.last().reaction.z,h*.5);
    near(s.residual(rig.inertias()),0);
    // Reverse sign at rest. Opposing bodies cannot pull each other.
    CylinderRig free({a,b});
    free.advance({{1,0,0}},h);
    near(free.accepted().speed.x,h/inertia);
    near(free.accepted().speed.z,0);
    check(!free.last().pushes);
    CylinderRig held({a,b});
    held.advance({{-1,0,0},0,0,2},.01);
    near(length(held.accepted().speed),0);
    check(held.last().pushes);
    auto apart=b;
    apart.origin.z=.1;
    CylinderRig separated({a,apart});
    separated.advance(drive,h);
    near(separated.accepted().speed.z,0);
    check(!separated.last().touches);
    // Contact discovery must also find nonadjacent list entries.
    auto distant=a;
    distant.origin.x=2;
    CylinderRig triple({a,distant,b});
    triple.advance(drive,h);
    near(triple.accepted().speed.z,s.speed.z);
    near(triple.accepted().speed.y,0);
    auto data=rig.checkpoint();
    check(!rig.reposition(std::array{a.origin,Vec{-.2,.2,0}})); // free endpoint, blocked path
    reject([&]{CylinderRig::restore({a,apart},data);});
    reject([&]{rig.advance({{0,1,0}},.01);});
    reject([&]{rig.advance(drive,.02,1e-8);}); // work limit after partial progress
    check(data==rig.checkpoint());
    rig.stop();
    near(rig.accepted().residual(rig.inertias()),0);
    reject([&]{CylinderRig overlap({a,a});});
    // Rotate both the experiment and the second bearing. At the crossing
    // both moment arms are still 0.1 m, independently of the angle.
    for(double angle:{.49,std::numbers::pi/2,2.35}) {
        auto world=Rigid::rotation({0,1,0},.74);
        auto x=a,y=b;
        x.orientation=world;
        y.orientation=world.compose(Rigid::rotation({1,0,0},angle));
        y.origin=x.at(x.parts[0].centre)+world.x*(2*r)-y.orientation.direction(y.parts[0].centre);
        CylinderRig skew({x,y});
        skew.advance(drive,h);
        near(skew.accepted().speed.x,s.speed.x);
        near(skew.accepted().speed.z,s.speed.z);
        near(length(skew.last().normal-world.x),0);
        near(length(skew.last().point-(x.at(x.parts[0].centre)+world.x*r)),0);
        check(skew.last().pushes && !skew.last().endPushes);
        CylinderRig opening({x,y});
        opening.advance({{1,0,0}},h);
        check(!opening.last().pushes);
        auto copy=CylinderRig::restore({x,y},skew.checkpoint());
        near(copy.accepted().angle.z,skew.accepted().angle.z);
        y.orientation=world;
        reject([&]{CylinderRig::restore({x,y},skew.checkpoint());});
    }
    // End face against a side. The first cylinder's cap touches, but
    // moving the second axis out by 1 mm leaves no reachable contact.
    detail::Solid left{{},{0,0,1},r,.05},right{{0,0,.075},{0,-1,0},r,.05};
    auto cap=detail::approach(left,right,.0001);
    check(cap && cap->end);
    near(cap->gap,0);
    near(cap->point.z,.05);
    near(cap->normal.z,1);
    right.c.z+=.001;
    check(!detail::approach(left,right,.0001));
    // Two rims. Each 25 mm circle has 20 mm remaining half-width at
    // a 15 mm offset. Move away 10 micrometres along the common normal.
    Vec n=Vec{1,.75,.75}*(1/std::sqrt(2.125));
    right.c=Vec{.04,.065,.065}+n*.00001;
    auto rim=detail::approach(left,right,.001);
    check(rim && rim->end && length(rim->normal-n)<.001);
    check(std::abs(rim->gap-.00001)<1e-9);
    check(length(rim->point-Vec{.02,.015,.05})<.000003);
    auto bad=b;
    bad.orientation.z={0,1,0};
    reject([&]{CylinderRig invalid({a,bad});});
    a.parts.push_back(a.parts[0]);
    reject([&]{CylinderRig duplicate({a,b});});
}
