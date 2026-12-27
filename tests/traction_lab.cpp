#include "traction_lab.hpp"
#include <source_location>
#include <string>

using namespace clearing;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("traction lab line "+std::to_string(loc.line()));
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
}
int main() {
    for(unsigned k=1;k<=9;++k) {
        TractionLab lab(k);
        for(auto style:{Style::grid,Style::mesh}) {
            auto visible=lab.scene(style,true);
            check(visible.items.size()<32768 && lab.scene(style,false).items.size()<visible.items.size());
        }
        for(int i=0;i<30;++i) lab.advance();
        auto &a=lab.lane(0).body(),&b=lab.lane(1).body();
        check(lab.lane(0).seconds()==lab.lane(1).seconds());
        switch(k) {
        case 1: check(std::abs(a.vx-2*b.vx/3)<1e-9 && !a.slip() && b.angle==0);break;
        case 2: check(a.vx>b.vx && !a.slip() && b.slip()<0);break;
        case 3: check(a.vx<0 && b.vx>0);break;
        case 4: check(a.y==a.radius && !a.slip() && b.slip()<0);break;
        case 5: check(b.width>a.width && std::abs(a.vx/b.vx-1.6)<1e-9);break;
        case 6: check(!a.slip() && b.slip()<0);break;
        case 7: check(!a.slip() && b.slip()>0);break;
        case 8: check(lab.lane(0).resting() && b.vx>0);break;
        case 9: check(lab.resting());break;
        }
        auto bytes=lab.checkpoint();
        auto other=TractionLab::restore(bytes);
        for(int n=0;n<360;++n) {lab.advance();other.advance();}
        check(lab.checkpoint()==other.checkpoint());
        if(k==1) check(lab.resting());
        bytes[8]=2; // invalid selection with fresh outer integrity field
        bytes.resize(bytes.size()-4);
        records::Writer w;
        w.data=std::move(bytes);
        w.put(records::checksum(w.data));
        reject([&]{TractionLab::restore(w.data);});
        w.data.pop_back();
        reject([&]{TractionLab::restore(w.data);});
    }
    TractionLab lab;
    lab.key('9');
    lab.advance();
    lab.key('\t');
    lab.key('E');lab.key('D');
    check(!lab.resting() && lab.selected()==1 && lab.lane(0).resting());
    lab.advance();
    check(lab.lane(1).body().vx>0 && lab.lane(0).body().vx==0);
    auto start=lab.lane(1).settings();
    for(int i=0;i<4;++i) lab.key('F');
    check(lab.lane(1).settings()==start);
    check(TractionLab::restore(lab.checkpoint()).checkpoint()==lab.checkpoint());
    lab.key('X');
    check(!lab.lane(1).settings().force && !lab.lane(1).settings().torque);
    reject([]{TractionLab invalid(10);});
}
