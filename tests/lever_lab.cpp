#include "lever_lab.hpp"
#include <source_location>
#include <string>
#include <random>

using namespace clearing;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("lever lab line "+std::to_string(loc.line()));
}
void reject(auto fn) {
    try { fn(); } catch(const std::invalid_argument &) {return;}
    check(false);
}
}
int main() {
    for(unsigned k=1;k<=9;++k) {
        LeverLab lab(k);
        auto &rig=lab.body();
        double initial=rig.kinetic()+rig.potential();
        for(auto style:{Style::grid,Style::mesh}) {
            auto scene=lab.scene(style,true);
            check(scene.items.size()<32768 && lab.scene(style,false).items.size()<scene.items.size());
        }
        for(int i=0;i<18;++i) lab.advance();
        check(lab.hasSample());
        double angle=rig.state().angle;
        if(k==1 || k==5) check(angle>0 && lab.pin(0).y<lab.pin(1).y);
        if(k==2 || k==4 || k==8) check(lab.resting() && rig.state().omega==0 && rig.drive()==0);
        if(k==3) check(angle<0 && rig.loads().left==2*rig.loads().right);
        if(k==6) check(angle<0 && lab.work()>0);
        if(k==7) check(rig.state().omega>0);
        if(k==9) check(lab.resting() && rig.drive()<0 && lab.sample().stopImpulse>0);
        auto bytes=lab.checkpoint();
        auto replay=LeverLab::restore(bytes);
        check(!replay.hasSample() && replay.checkpoint()==bytes);
        for(int i=0;i<240;++i) {
            lab.advance();replay.advance();
            auto total=rig.kinetic()+rig.potential()+lab.loss()+lab.residual();
            check(std::abs(total-initial-lab.work())<1e-8);
        }
        check(lab.resting() && replay.checkpoint()==lab.checkpoint());
        if(k==1 || k==5) check(rig.state().angle==rig.beam().limit && lab.loss()>0);
        if(k==7) check(rig.state().angle==-rig.beam().limit && lab.loss()>0);
        bytes.back()^=32;
        reject([&]{LeverLab::restore(bytes);});
    }

    // With a shut valve an equal pair stays tilted. Release the same
    // system, then use an axle input to reverse the head and the flow.
    LeverLab water(10);
    auto initial=water.potential();
    for(int i=0;i<90;++i) water.advance();
    check(water.resting() && water.body().state().angle==.03 && !water.line()->rate());
    water.key(' ');
    check(water.line()->rate()<0 && !water.resting());
    auto bytesBefore=water.checkpoint();
    reject([&]{water.advance(2);});
    check(water.checkpoint()==bytesBefore);
    for(int i=0;i<420;++i) {
        if(i==180) water.key('D');
        if(i==300) water.key('X');
        water.advance();
        auto &liquid=*water.line();
        auto &beam=water.body();
        check(liquid.seconds()==beam.state().time && liquid.tank(0).water.kg+liquid.tank(1).water.kg>3.999999);
        check(beam.loads().left==4+liquid.tank(0).water.kg && beam.loads().right==4+liquid.tank(1).water.kg);
        check(std::abs(initial+water.work()-water.loss()-water.hydraulicLoss()-
              beam.kinetic()-water.potential())<1e-7);
        if(i==179) check(water.resting() && liquid.tank(0).water.kg>3.99 && beam.state().angle==.25);
        if(i%17==0) water=LeverLab::restore(water.checkpoint());
    }
    check(water.resting() && water.line()->tank(1).water.kg>3.99 && water.body().state().angle==-.25);
    for(auto style:{Style::grid,Style::mesh}) check(water.scene(style,true).items.size()<32768);
    std::mt19937 rng(213);
    for(unsigned i=0;i<12000;++i) {
        if(rng()%18==0) water.key("ADQE X"[rng()%6]);
        water.advance();
        if(i%101==0) {
            auto copy=LeverLab::restore(water.checkpoint());
            check(copy.checkpoint()==water.checkpoint());
            copy.advance();
            water.advance();
            check(copy.checkpoint()==water.checkpoint());
        }
    }
    LeverLab lab(9);
    lab.advance();
    lab.key('R');
    check(!lab.resting() && !lab.hasSample() && lab.exchange()>0);
    lab.advance();
    check(lab.body().state().omega>0);
    lab.key('\t');lab.key('L');lab.key('D');
    check(lab.body().loads().right==7.1);
    lab.key('Q');lab.key('G');
    check(lab.showEnergy() && lab.body().loads().torque==5);
    auto copy=LeverLab::restore(lab.checkpoint());
    check(copy.selected()==1 && !copy.showEnergy());
    for(int k:{'J','A','X','E','X'}) {
        lab.key(k);copy.key(k);
        lab.advance();copy.advance();
        check(lab.checkpoint()==copy.checkpoint());
    }
    check(lab.body().loads().right==6 && !lab.body().loads().torque);
    auto bytes=lab.checkpoint();
    records::Writer w;
    w.data.assign(bytes.begin(),bytes.end()-4);
    w.data[8]=2;
    w.put(records::checksum(w.data));
    reject([&]{LeverLab::restore(w.data);});
    // A valid outer checksum does not authorize a second credit for
    // exchanging weights. Preserve the underlying pose and control data.
    records::Writer changed;
    changed.data.assign(bytes.begin(),bytes.begin()+12);
    changed.real(lab.exchange()+1);
    changed.data.insert(changed.data.end(),bytes.begin()+20,bytes.end()-4);
    changed.put(records::checksum(changed.data));
    reject([&]{LeverLab::restore(changed.data);});
    lab.key('4');lab.advance();
    check(lab.resting());
    lab.key('L');lab.advance();
    check(lab.body().state().omega>0);
    reject([]{LeverLab invalid(0);});
}
