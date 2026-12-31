// RUN-02 through RUN-04. One command remains due at the save boundary.
// This driver owns the queue. Terrain retains its usual survey format.
#include "terrain.hpp"
#include <cstdlib>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using save::Bytes;
using records::valid;

void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("survey commit line "+std::to_string(p.line()));
}
constexpr unsigned recipe=0x31444e50; // PND1, cut the selected landing before advancing
constexpr Terrain::Cell landing{-881,44,18};
Bytes pending(const Terrain &t,const Walker &w) {
    records::Writer out;
    out.put(recipe);
    out.wide(t.world().revision());
    auto world=t.checkpoint(w);
    out.data.insert(out.data.end(),world.begin(),world.end());
    records::seal(out);
    return out.data;
}
void resume(records::View data,Terrain &state,Walker &w) {
    auto r=records::openChecked(data);
    valid(r.get()==recipe);
    auto revision=r.wide();
    Walker pose;
    auto loaded=Terrain::restore(r.rest,pose);
    valid(loaded.world().revision()==revision && loaded.liquid() &&
          loaded.liquid()->site()==reach::site && !loaded.liquid()->flights().empty());
    auto hit=loaded.target(pose);
    valid(hit && hit->cell==landing);
    loaded.excavate(pose);
    valid(loaded.world().revision()==revision+1 && loaded.world().surface(-881,18)==44);
    state=std::move(loaded);
    w=pose;
}

Bytes continueFlow(Terrain &t,Walker &w,int observer) {
    for(unsigned tick=20;tick<180;++tick) {
        if(observer && tick%8==4) {
            auto measure=[&] {
                check(t.world().surface(-881,18)==44);
                check(t.liquid()->balance().receiver>=0.);
                (void)t.target(w);
            };
            if(observer==1)measure();
            t.projectCorners(t.prepare(w.eye));
            if(observer==2)measure();
        }
        t.advance(true);
    }
    check(t.liquid()->balance().receiver>0);
    return t.checkpoint(w);
}
struct Pair {Bytes before,after;};
Pair exercise(const Bytes &base) {
    Walker w;
    auto t=Terrain::restore(base,w);
    t.visit(w,14);
    t.paused=true;
    check(!t.liquid());
    t.pump(19000.);
    t.earthworks(w,reach::Plan::channel);
    w={{-880.5,48.5,18.5},0,-1.47};
    for(int i=0;i<20;i++)t.advance(true);
    check(!t.liquid()->flights().empty());
    auto before=pending(t,w);
    auto world=t.checkpoint(w);
    // Reseal incompatible inner and outer versions and a stale revision,
    // so that each rejection exercises more than a checksum mismatch.
    for(int trial=0;trial<4;trial++) {
        records::Writer invalid{before};
        if(!trial)invalid.data.back()^=1;
        else {
            invalid.data.resize(invalid.data.size()-4);
            if(trial==3) {
                records::Writer inner{world};
                inner.data.resize(inner.data.size()-4);
                check(records::Reader{world}.get()==0x42565253);
                inner.data[4]=255;
                records::seal(inner);
                std::copy(inner.data.begin(),inner.data.end(),invalid.data.begin()+12);
            } else invalid.data[trial==1?0:4]^=1;
            records::seal(invalid);
        }
        try {resume(invalid.data,t,w);check(false);}
        catch(const std::invalid_argument &) {}
        check(world==t.checkpoint(w));
    }
    // The control never passes through the pending queue loader.
    t.excavate(w);
    auto after=continueFlow(t,w,0);
    for(int i:{1,2}) {
        resume(before,t,w);
        check(continueFlow(t,w,i)==after);
    }
    std::cout<<"pending "<<before.size()<<" final "<<after.size()
             <<" received kg "<<t.liquid()->balance().receiver<<'\n';
    return {before,after};
}
int boundary;
void stop(save::Boundary b) {
    if(int(b)==boundary)std::_Exit(73);
}
}

int main(int argc,char **argv) try {
    if(argc>=3) {
        std::filesystem::path root(argv[1]);
        auto file=root/"slot";
        std::string op=argv[2];
        if(op=="prepare") {
            Walker w;
            Terrain t;
            t.populate(true,true,3701,true,Uplands::Recipe::wild);
            t.visit(w,14);t.paused=true;
            auto pair=exercise(t.checkpoint(w));
            for(int i=3;i<argc;++i) {
                auto run=exercise(save::read(argv[i]));
                Walker camera;
                auto expected=Terrain::restore(run.after,camera);
                check(expected.liquid()->checkpoint(expected.world())==[&] {
                    auto control=Terrain::restore(pair.after,camera);
                    return control.liquid()->checkpoint(control.world());
                }());
                // The actual client captures include independent Crown history.
                if(i>3)check(pair.after==run.after && pair.before==run.before);
                pair=std::move(run);
            }
            save::publish(root/"before",pair.before);
            save::publish(root/"after",pair.after);
            save::publish(file,pair.before);
        } else if(op=="old" || op=="new") {
            auto bytes=save::read(file);
            auto result=save::read(root/"after");
            if(op=="old") {
                check(bytes==save::read(root/"before"));
                Terrain t;
                Walker w;
                resume(bytes,t,w);
                check(continueFlow(t,w,0)==result);
            } else check(bytes==result);
        } else {
            boundary=std::stoi(op);
            save::publish(file,save::read(root/"after"),stop);
            check(false);
        }
    } else throw std::runtime_error("use survey_commit.cmake");
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
