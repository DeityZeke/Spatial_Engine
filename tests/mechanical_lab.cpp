#include "mechanical_lab.hpp"
using namespace clearing;

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("lab control failed");
}
}
int main() {
    for (int kit='1';kit<='4';++kit) {
        MechanicalLab lab;
        check(lab.key(kit));
        for(int t=0;t<180;++t) lab.advance();
        auto saved=lab.checkpoint();
        auto m=lab.read();
        double i=lab.body().properties().inertia;
        check(std::abs(m.omega-12/i)<1e-12 && std::abs(m.radians-18/i)<1e-12);
        check(!lab.key('1') && lab.checkpoint()==saved);
        auto twin=MechanicalLab::restore(saved);
        for(auto style:{Style::grid,Style::mesh}) {
            auto scene=lab.scene(style,m.radians);
            // The cream radial index follows the sampled physical angle.
            auto p=lab.body().parts()[0];
            auto point=lab.body().mount().frame.origin+
                Vec{.13*std::cos(m.radians),.13*std::sin(m.radians),p.centre-.04};
            auto hit=scene.first(point,{0,0,1},.018);
            check(hit.closestKnown.has_value());
            bool found=false;
            for(auto &item:scene.items) if(item.color==0xffe6a6 && item.bounds().lo.z<point.z+.018) {
                Scene mark;
                mark.items.push_back(item);
                if(mark.first(point,{0,0,1},.018).closestKnown) {found=true;break;}
            }
            check(found);
        }
        for(int t=0;t<500;++t) {
            if(t==10 || t==80 || t==121 || t==270 || t==410) {
                int k=t==10?'B':t==80?'L':t==121?'R':t==270?'X':'4';
                check(lab.key(k) && twin.key(k));
            }
            lab.advance();
            twin.advance();
            (void)lab.read();
            auto view=lab.body().sample(lab.time()+17);
            check(std::abs(view.residual(lab.body().properties().inertia))<1e-8);
        }
        check(lab.checkpoint()==twin.checkpoint());
        check(lab.read()==twin.read() && lab.read().omega==0);
        lab.key('X');
        check(!lab.body().settings().brake);
        saved[12]^=1;
        try { lab=MechanicalLab::restore(saved); check(false); }
        catch(const std::invalid_argument &) {}
    }
}
