#include "air_lab_fixture.hpp"
#include <iostream>

using namespace lab_replay;
namespace {
void compare(Replay &a,Replay &b) {
    for(int i=0;i<4;++i) {
        auto x=a.sample(i),y=b.sample(i);
        check(x.temp==y.temp && x.oxygen==y.oxygen && x.upper==y.upper && x.room==y.room);
        check(x.wood==y.wood && x.fire==y.fire && x.wall==y.wall && x.shaft==y.shaft && x.core==y.core);
    }
}
void sequence() {
    Replay grid(Style::grid),mesh(Style::mesh);
    for(auto phase:script) {
        auto name=std::string_view(phase.name);
        grid.edit(phase);
        mesh.edit(phase);
        int count=name=="seal"?300:name=="purge"?200:40;
        for(int i=0;i<count;++i) {
            for(auto s:{&grid,&mesh}) {
                s->step();
                s->audit();
            }
            compare(grid,mesh);
            if(i==19 && (name=="breach" || name=="wind" || name=="purge")) {
                auto bytes=mesh.checkpoint();
                auto cold=Replay::restore(Style::mesh,bytes);
                check(bytes==cold.checkpoint());
                auto live=mesh;
                for(int j=0;j<12;++j) {
                    cold.step();
                    live.step();
                    cold.audit();
                    check(cold.lab.checkpoint()==live.lab.checkpoint());
                    for(int mode:{2,3}) {
                        auto x=cold.sample(mode),y=live.sample(mode);
                        check(std::abs(x.temp-y.temp)<1 && std::abs(x.oxygen-y.oxygen)<.001);
                        check(std::abs(x.room-y.room)<.001 && std::abs(x.wood-y.wood)<.0001);
                    }
                }
            }
        }
        for(int mode=0;mode<4;++mode) {
            auto v=grid.sample(mode);
            check(phase.lit?v.fire>0:!v.fire);
            if(name=="vent" || name=="uncap") check(v.shaft>.01);
            if(name=="cap") check(std::abs(v.shaft)<.02);
            if(name=="purge") check(v.wall>0 && v.room<.04);
        }
    }
}
}
int main() {
    try {sequence();}
    catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
