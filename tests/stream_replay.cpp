#include "basin_view.hpp"
#include "survey_origin.hpp"
#include <chrono>
#include <iostream>
#include <source_location>
namespace {
using namespace clearing;
void check(bool value,std::source_location at=std::source_location::current()){
    if(!value)throw std::runtime_error("stream replay "+std::to_string(at.line()));
}
save::Bytes advance(save::Bytes start,bool stream) {
    Walker w;
    auto t=Terrain::restore(start,w);
    check(t.visitGallery(w) && t.gallery->release());
    t.visit(w,14);
    check(!t.liquid());
    t.pump(19000.);
    t.earthworks(w,reach::Plan::channel);
    t.limestone.emplace(false);
    check(t.limestone->edit(t.limestone->revision(),true));
    t.limestonePaused=false;
    auto top=t.uplands->crown->point(t.uplands->crown->pass);
    auto see=[&]{
        t.visitScenic(w,{top+Vec{2,21,1},top,"Crown"});
        check(t.uplands->live() && t.materialAt(top-Vec{0,.01,0})!=Rock::unknown);
        t.uplands->publish([](unsigned,auto){});
        t.visit(w,35);
        check(t.basin());
        packBasin(t,[](unsigned,auto){});
        t.fullBasin=t.dirtyChips=t.dirtyProfile=false;
        t.dirtyBasin={};
    };
    size_t released=0;
    for(int round=0;round<3;++round){
        see();
        auto loaded=t.storageBytes();
        check(t.visitGallery(w));
        if(stream) {
            t.retireDistantBasin(w.eye);
            t.uplands->retire();
            check(!t.uplands->live() && !t.basin() && t.hasBasin());
            check(t.materialAt(top)==Rock::unknown && loaded>t.storageBytes());
            released=std::max(released,loaded-t.storageBytes());
        }
        t.gallery->seal(Terrain::Gallery::north,round==1);
        auto ticks=t.uplands->crown->steps();
        for(int k=0;k<120;++k)t.advance(true);
        check(t.uplands->crown->steps()==ticks+20);
        check(std::abs(t.uplands->crown->inventory().kg-2400000.)<1.e-6);
        check(std::abs(t.gallery->inventory().smoke+t.gallery->exported().smoke-1000.)<1.e-7);
        if(stream){
            check(!t.uplands->live() && !t.basin());
            auto bytes=t.checkpoint(w);
            auto next=Terrain::restore(bytes,w);
            check(next.checkpoint(w)==bytes);
            t=std::move(next);
        }
    }
    see();
    auto bytes=t.checkpoint(w);
    std::cout<<"released "<<released<<" bytes, checkpoint "<<bytes.size()<<", runoff "<<t.liquid()->balance().receiver
             <<" kg, tracer "<<t.gallery->inventory().smoke<<" g\n";
    return bytes;
}
}
#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkStream() {
    auto origin=survey_test::origin(nullptr);
    auto direct=advance(origin,false);
    check(advance(origin,true)==direct);
    return "Continuous and reloaded histories match.\n"+std::to_string(direct.size())+" checkpoint bytes\nCrown, gallery, limestone and runoff";
}
}
#else
int main(int argc,char **argv) {
    for(int i=1;i<std::max(argc,2);++i){
        auto bytes=survey_test::origin(argc==1?nullptr:argv[i]);
        auto continuous=advance(bytes,false);
        check(advance(bytes,true)==continuous);
    }
}
#endif
