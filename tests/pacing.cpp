#include "pacing.hpp"
#include "presentation_mode.hpp"
#include "terrain_frame.hpp"
#include "eye_playback.hpp"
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
void sharedCamera() {
    // The owner walks 40 mm per tick and publishes every third tick.
    // A delayed packet and an extra publication must not change speed.
    using clearing::shared::EyePlayback;
    using spatial::Vec;
    for(int fps:{30,60,120,144}) {
        EyePlayback playback;
        constexpr std::uint64_t epoch=1ULL<<55;
        int received=0;
        for(int frame=0;frame<=fps;++frame) {
            double t=frame*60./fps;
            if(int(t)/3*3>received && !(t>=12 && t<13))received=int(t)/3*3;
            if(t>=22 && t<24)received=22;
            auto pos=playback.sample(1,2,epoch+received,{4096,0,.04*received},frame?60./fps:0.);
            check(std::abs(pos.z-.04*std::max(0.,t-4.))<1e-10);
        }
    }
    EyePlayback view;
    Vec a{1,2,3},b{4,5,6};
    check(view.sample(1,1,0,a,0)==a);
    check(view.sample(1,1,3,b,3)==a);
    check(view.sample(1,1,3,b,2)==Vec{2,3,4});
    check(view.sample(1,1,3,b,4)==b); // no extrapolation
    check(view.sample(1,2,6,a,1)==a); // travel or close-up
    check(view.sample(2,2,9,b,1)==b); // new generation
    check(view.sample(2,2,12,a,1,true)==a); // back to walking
    check(view.sample(2,2,21,b,1)==b); // missing snapshots
    check(view.sample(2,2,24,a,10)==a); // paused renderer
    check(view.sample(2,2,0,b,1)==b);
    // Early delivery must not produce a one-frame velocity spike.
    EyePlayback early;
    auto sample=[&](unsigned t,double dt){return early.sample(1,1,t,{double(t),0,0},dt).x;};
    sample(0,0);
    sample(3,3);
    double before=sample(6,3);
    double mid=sample(6,1);
    double after=sample(9,1);
    check(mid-before==1 && after-mid>=1 && after-mid<=1.031);
}
int main() {
    retention();
    sharedCamera();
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
