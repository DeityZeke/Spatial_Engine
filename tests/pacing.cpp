#include "pacing.hpp"
#include "presentation_mode.hpp"
#include "terrain_frame.hpp"
#include <stdexcept>
#include <utility>

using namespace std::chrono_literals;
using clearing::FrameBudget;
using preview::Presentation;
using preview::selectPresentation;
void check(bool ok) {
    if(!ok)throw std::runtime_error("pacing policy");
}
void retention() {
    preview::TerrainFrame frame;
    preview::Camera camera{};
    std::array<preview::WindTrail,2> markers{};
    auto publish=[&](std::span<const preview::WindTrail> inputs={}) {
        check(!frame.prepare(camera,inputs));
        frame.submitted();
        check(frame.prepare(camera,inputs));
    };
    check(!frame.prepare(camera,{})); // discarded without presentation
    publish();
    frame.invalidate(); // new page, same view
    check(!frame.prepare(camera,{}));
    frame.invalidate(); // superseded before submission
    frame.submitted();
    publish();
    for(float *part:{&camera.eye[0],&camera.forward[2],&camera.time,&camera.lowerExtinction,
                     &camera.lamp[1],&camera.fire[2],&camera.rain,&camera.lit,&camera.cough}) {
        *part=1.f;
        publish();
    }
    camera.highlight+=4;
    publish();
    publish(markers);
    markers[1].phase=1.f;
    publish(markers);
    std::swap(markers[0],markers[1]);
    publish(markers);
    auto one=std::span(markers).first(1);
    publish(one);
    markers[1].phase=2.f;
    check(frame.prepare(camera,one));
    markers[0].centre[2]=2.f;
    publish(one);
    try {frame.prepare(camera,std::array<preview::WindTrail,17>{});check(false);}
    catch(const std::length_error &) {}
    check(frame.prepare(camera,one));
    preview::TerrainInstallation site;
    site.nodes.push_back({{0,0,0},1,{1,1,1},0x203040});
    auto display=[&] {
        check(!frame.prepare(camera,one,&site));
        frame.submitted();
        check(frame.prepare(camera,one,&site));
    };
    display();
    site.header.watts=4500;
    display();
    site.nodes.front().colour+=1;
    display();
    site.nodes.front().high[0]=1.25f;
    display();
    site.nodes.push_back(site.nodes.front());
    display();
    publish(one); // departed, identical camera and indicators
    display(); // return
}
int main() {
    retention();
    auto frame=FrameBudget::Time{};
    auto sim=frame+3ms;
    check(FrameBudget::parse("").fps==60);
    check(FrameBudget::parse("legacy").deadline(frame,sim)==sim+16ms);
    check(FrameBudget::parse("0").deadline(frame,sim)==frame);
    for(auto request:{"30","60","120","144","1000"}) {
        auto cap=FrameBudget::parse(request);
        auto duration=cap.deadline(frame,sim)-frame;
        check(duration*cap.fps>=1s && (duration-FrameBudget::Time::duration{1})*cap.fps<1s);
    }
    for(auto bad:{"-1","1.5","60Hz","1001","4294967296"}) {
        try {FrameBudget::parse(bad);check(false);}catch(const std::invalid_argument &){}
    }
    try {preview::presentation("invalid");check(false);}catch(const std::invalid_argument &){}
    check(preview::presentation("gpu")==Presentation::fifo);
    for(bool mailbox:{false,true})for(bool immediate:{false,true}) {
        check(selectPresentation(Presentation::fifo,mailbox,immediate)==Presentation::fifo);
        check(selectPresentation(Presentation::mailbox,mailbox,immediate)==
              (mailbox?Presentation::mailbox:Presentation::fifo));
        check(selectPresentation(Presentation::immediate,mailbox,immediate)==
              (immediate?Presentation::immediate:Presentation::fifo));
    }
}
