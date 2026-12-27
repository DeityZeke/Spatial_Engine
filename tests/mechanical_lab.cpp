#include "mechanical_lab.hpp"
#include "gear_lab.hpp"
#include "train_lab.hpp"
#include "peg_lab.hpp"
#include "yaw_lab.hpp"
#include "mill_lab.hpp"
#include "block_lab.hpp"
#include <iostream>
using namespace clearing;

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("lab control failed");
}
}
int main() {
    for(unsigned k=1;k<=9;++k) {
        BlockLab lab(k);
        for(auto style:{Style::grid,Style::mesh}) check(lab.scene(style,true).items.size()<32768);
        for(int n=0;n<12;++n) lab.advance();
        if(k==6) check(lab.body().bodies()[0].centre.x>-.7 && lab.body().bodies()[1].centre.x==.38);
        auto bytes=lab.checkpoint();
        auto other=BlockLab::restore(bytes);
        for(int n=0;n<240;++n) {
            if(k==5 && n==60) {lab.key('G');other.key('G');}
            lab.advance();other.advance();
        }
        check(lab.checkpoint()==other.checkpoint());
        auto &rig=lab.body();
        auto b=rig.bodies();
        if(k==1) check(rig.resting() && b[0].centre.y==b[1].centre.y);
        if(k==2) {
            check(rig.resting());
            lab.key('D');lab.key('D');lab.advance();
            check(b[0].velocity.x>0);
        }
        if(k==3 || k==4) check(b[1].centre.x>.1);
        if(k==5) check(rig.resting() && b[0].centre.y<.4 && rig.load(2).carried>300);
        // Wind starts just the oak board. Impact then moves the stone.
        if(k==6) check(b[0].centre.x>0 && b[1].centre.x>.38 && rig.resting());
        if(k==7) check(b[0].centre.x>0 && b[1].centre.x==.38);
        if(k==8) check(rig.resting() && b[0].centre.x==-.7);
        if(k==9) check(b[1].centre.x>.38);
        if(k==8) {
            double mass=b[0].mass();
            lab.key('Y');
            check(std::abs(b[0].mass()-1.5*mass)<1e-9 && !rig.resting());
            lab.key('M');lab.advance();
            check(rig.resting() && b[0].density==2600);
        }
        bytes.back()^=4;
        try {BlockLab::restore(bytes);check(false);}
        catch(const std::invalid_argument &) {}
    }
    {
        // Fixed-head baseline. Rebase Sail Lab onto the crossing without
        // moving any parts relative to one another. The new carrier is held.
        PegLab fixed(2,true,true);
        auto parts=fixed.body().geometry();
        auto &input=parts.front();
        input.origin.z=-.559;
        for(auto &p:input.parts) p.centre.z+=.559;
        for(auto &p:input.panels) p.centre.z+=.559;
        mechanics::CylinderRig held(parts,mechanics::Carrier{.32,{}});
        for(int i=0;i<240;++i) {
            auto u=fixed.settings();
            u.lockCarrier=true;
            u.torque.x=fixed.field()->sample(fixed.body()).moment.z;
            held.advance(u,1./60);
            fixed.advance();
            check(held.accepted().angle.y==0 && held.last().contactWork.y==0);
            check(length(held.accepted().angle-fixed.body().accepted().angle)<1e-7);
        }
    }
    {
        MillLab coasting;
        for(int i=0;i<150;++i) coasting.advance();
        auto &drive=coasting.body();
        auto previous=drive.accepted();
        coasting.key('G');
        check(coasting.apart() && drive.accepted().angle==previous.angle &&
              drive.accepted().speed==previous.speed);
        auto resumed=MillLab::restore(coasting.checkpoint());
        for(int i=0;i<30;++i) {
            coasting.advance();
            resumed.advance();
            check(!drive.last().pushes);
        }
        auto after=drive.accepted();
        check(coasting.checkpoint()==resumed.checkpoint());
        check(std::abs(after.speed.z)<std::abs(previous.speed.z) && after.useful>previous.useful);
        check(after.angle.z!=previous.angle.z);

        MillLab standard,heavy(6);
        check(standard.body().inertias().z<heavy.body().inertias().z);
        for(unsigned k=1;k<=9;++k) {
            MillLab mill(k);
            auto &body=mill.body();
            for(auto style:{Style::grid,Style::mesh})
                check(mill.scene(style,true).items.size()<32768);
            double pos=0,neg=0,work=0,brake=0;
            Vec contact{},drive{};
            for(int i=0;i<360;++i) {
                if(i==180) for(int n=0;n<6;++n) mill.key('Q');
                auto before=body.accepted();
                mill.advance();
                auto q=body.last();
                auto a=body.accepted();
                pos+=q.output.positiveRadians;
                neg+=q.output.negativeRadians;
                work+=q.output.work;
                brake+=q.output.brakeHeat;
                drive=drive+q.driveWork;
                contact=contact+q.contactWork;
                check(q.depth<1e-7 && std::abs(a.residual(body.inertias()))<1e-8);
                check(std::abs(pos-neg-a.angle.z)<1e-8);
                check(std::abs(work-a.useful)<1e-8);
                check(std::abs((pos+neg)*mill.settings().load-work)<1e-8);
                check(std::abs(contact.x+contact.y+contact.z+a.contactLoss)<1e-8);
                check(std::abs(drive.x+drive.y-(a.supplied-a.returned))<1e-8);
                check(std::abs(q.reaction.y-q.reaction.z)<1e-10);
                check(std::abs(q.output.work-(a.useful-before.useful))<1e-9);
            }
            auto s=body.accepted();
            if(k==1) check(s.angle.y==0 && work>10);
            if(k==2) check(work>5 && s.angle.y<0);
            if(k==3) check(s.angle.x==0 && drive.x==0 && pos>0 && neg>0 && work>1);
            if(k==4) check(brake>work && s.speed.z==0);
            if(k==5) check(contact==Vec{} && work==0 && s.angle.z==0);
            if(k==9) check(work==0 && length(s.speed)>0);
            mill.key('K');mill.key('J');mill.key('L');
            auto bytes=mill.checkpoint();
            auto replay=MillLab::restore(bytes);
            for(int i=0;i<60;++i){mill.advance();replay.advance();}
            check(mill.checkpoint()==replay.checkpoint());
            bytes.back()^=1;
            try {MillLab::restore(bytes);check(false);}
            catch(const std::invalid_argument &) {}
        }
        standard.key('G');
        check(standard.apart());
        standard.key('G');
        check(!standard.apart());
        standard.key('G');
        bool blocked=false;
        for(int i=0;i<60;++i) {
            standard.advance();
            auto before=standard.checkpoint();
            standard.key('G');
            if(standard.apart()) {
                check(before==standard.checkpoint());
                blocked=true;
                break;
            }
            standard.key('G');
        }
        check(blocked);
    }
    {
        YawLab normal,extended(3),wide(4),heavy(6),vane(7),forward(8);
        check(normal.loads().carrier>0 && normal.loads().childOnCarrier<0);
        check(std::abs(extended.loads().carrier/normal.loads().carrier-1.08/.74)<1e-10);
        check(std::abs(wide.loads().carrier/normal.loads().carrier-1.4)<1e-10);
        check(forward.loads().carrier==-vane.loads().carrier);
        normal.advance();heavy.advance();
        check(heavy.body().accepted().carrier.speed<normal.body().accepted().carrier.speed);
        for(unsigned k=1;k<=9;++k) {
            YawLab lab(k);
            for(auto style:{Style::grid,Style::mesh})
                check(lab.scene(style,true).items.size()<32768);
            bool overshot=false;
            auto &b=lab.body();
            auto &s=b.accepted();
            for(int i=0;i<480;++i) {
                lab.advance();
                overshot|=lab.error()<0;
                check(std::abs(s.carrier.residual(b.carrierInertia()))<1e-8);
                check(std::abs(s.child.residual(b.childInertia()))<1e-8);
            }
            if(k==1 || k==9) check(s.carrier.radians==0 && s.carrier.supplied==0);
            if(k==9) check(s.child.speed>10);
            if(k==5 || k==8) check(std::abs(lab.error())>170);
            if(k==5) check(s.child.speed<0);
            if(k==7 || k==1 || k==8) check(s.child.speed==0);
            if(k==7) check(std::abs(lab.error())<1);
            if(k==2) check(overshot && std::abs(lab.error())<8);
            lab.key('A');lab.key('R');lab.key('Q');lab.key('L');
            auto bytes=lab.checkpoint();
            auto replay=YawLab::restore(bytes);
            for(int i=0;i<120;++i){lab.advance();replay.advance();}
            check(lab.checkpoint()==replay.checkpoint());
            bytes.back()^=1;
            try {YawLab::restore(bytes);check(false);}
            catch(const std::invalid_argument &) {}
            lab.key('X');
            check(!s.carrier.speed && !s.child.speed && lab.speed()==0);
        }
    }
    {
        auto torque=[](const PegLab &l){return l.field()->sample(l.body()).moment.z;};
        PegLab lab(2,true,true),opposite(3,true,true),missing(4,true,true),light(5,true,true);
        const auto &rig=lab.body();
        auto start=torque(lab);
        check(start>4 && std::abs(start+torque(opposite))<1e-10);
        check(std::abs(.75*start-torque(missing))<1e-10);
        check(missing.body().inertias().x<rig.inertias().x);
        check(light.body().inertias().z<rig.inertias().z);
        check(torque(light)==start && lab.settings().torque==Vec{});
        for(unsigned k:{1,2,6}) {
            PegLab control(k,true,true);
            if(k==2) control.key(' ');
            for(int i=0;i<60;++i) control.advance();
            check(length(control.body().accepted().speed)<1e-10);
        }
        auto screens=lab;
        screens.key('F');
        auto half=torque(screens);
        screens.key('F');
        check(start>half && half>torque(screens) && torque(screens)>0);
        for(auto style:{Style::grid,Style::mesh})
            check(screens.scene(style,true).items.size()<32768);
        screens.key('R');
        check(std::abs(start+torque(screens))<1e-10);
        for(int i=0;i<7;++i) screens.key('A');
        check(std::abs(start+4*torque(screens))<1e-10);
        for(int i=0;i<240;++i) {
            auto before=rig.accepted();
            auto t=torque(lab);
            lab.advance();
            auto after=rig.accepted();
            check(std::abs(after.supplied-before.supplied-(after.returned-before.returned)
                -t*(after.angle.x-before.angle.x))<1e-9);
            check(std::abs(after.residual(rig.inertias()))<1e-8);
        }
        check(rig.accepted().useful>10 && rig.accepted().speed.z<0 && torque(lab)<start);
        lab.key(' ');
        check(torque(lab)<0);
        lab.advance();
        check(rig.accepted().returned>0);
        auto mounts=rig.geometry();
        mounts.front().panels.front().normalCoefficient+=.1;
        try {mechanics::CylinderRig::restore(mounts,rig.checkpoint());check(false);}
        catch(const std::invalid_argument &) {}
        screens.key('G');screens.key('E');screens.key('L');
        screens.advance();
        auto other=PegLab::restore(screens.checkpoint());
        for(int i=0;i<60;++i){screens.advance();other.advance();}
        check(other.apart() && screens.checkpoint()==other.checkpoint());
        PegLab braked(2,true,true);
        braked.key('B');
        for(int i=0;i<120;++i) braked.advance();
        check(length(braked.body().accepted().speed)<1e-7);
    }
    for(unsigned k=1;k<=7;++k) {
        PegLab lab(k);
        for(auto style:{Style::grid,Style::mesh})
            check(lab.scene(style,true).items.size()<32768);
        int active=0;
        for(int i=0;i<360;++i) {
            lab.advance();
            auto q=lab.body().last();
            active+=q.pushes!=0;
            check(q.depth<1e-7);
        }
        auto s=lab.body().accepted();
        check(std::abs(s.residual(lab.body().inertias()))<1e-8);
        if(k==1 || k==6) {
            check(!active && s.angle.z==0 && s.useful==0);
            check(bool(lab.body().last().touches)==(k==1));
        } else if(k==4) {
            check(active>0 && active<60 && s.angle.z<0 && s.speed.z==0 && s.speed.x>10);
        } else if(k==5) {
            check(s.angle.x>.8 && length(s.speed)<1e-8 && lab.body().last().pushes);
        } else {
            check(s.useful>35 && s.angle.x>18 && s.angle.z<0);
            double ratio=k==7?.75:1;
            check(std::abs(s.angle.z/s.angle.x+ratio)<.01);
        }
        auto bytes=lab.checkpoint();
        auto other=PegLab::restore(bytes);
        lab.key('R');
        other.key('R');
        for(int i=0;i<60;++i) {lab.advance();other.advance();}
        check(other.checkpoint()==lab.checkpoint());
        if(k==5) check(lab.body().accepted().speed.z>1);
        bytes.back()^=1;
        try {PegLab::restore(bytes);check(false);}
        catch(const std::invalid_argument &) {}
        lab.key('X');
        check(lab.body().accepted().speed==Vec{});
    }
    {
        PegLab lab;
        for(int i=0;i<80;++i) lab.advance();
        auto s=lab.body().accepted();
        lab.key('G');
        check(lab.apart() && lab.body().accepted().speed==s.speed);
        lab=PegLab::restore(lab.checkpoint());
        for(int i=0;i<100;++i) lab.advance();
        check(lab.body().accepted().speed.z==0);
        bool blocked=false;
        for(int i=0;i<100;++i) {
            auto before=lab.checkpoint();
            lab.key('G');
            if(lab.apart()) {check(before==lab.checkpoint());blocked=true;}
            else if(blocked) break;
            else lab.key('G');
            lab.advance();
        }
        check(blocked && !lab.apart());
    }
    for(unsigned k=1;k<=9;++k) {
        PegLab lab(k,true);
        int touched=0,ends=0;
        for(int i=0;i<360;++i) {
            lab.advance();
            auto q=lab.body().last();
            touched+=q.pushes!=0;
            ends+=q.endPushes;
            check(q.depth<1e-7);
        }
        auto s=lab.body().accepted();
        check(std::abs(s.residual(lab.body().inertias()))<1e-8);
        if(k==1 || k==6 || k==8) check(!touched && s.angle.z==0);
        else if(k==4) check(touched && touched<60 && s.angle.z<0 && s.speed.z==0);
        else if(k==5) check(length(s.speed)<1e-7 && s.angle.x>.5 && lab.body().last().pushes);
        else {
            check(s.useful>35 && s.angle.x>18);
            check(std::abs(s.angle.z/s.angle.x+(k==7?.75:1))<.01);
            if(k==9) check(ends>100);
        }
        for(auto style:{Style::mesh,Style::grid})
            check(lab.scene(style,true).items.size()<32768);
        auto replay=PegLab::restore(lab.checkpoint());
        check(replay.perpendicular());
        for(auto *p:{&lab,&replay}) {
            p->key('R');
            for(int i=0;i<60;++i) p->advance();
        }
        check(replay.checkpoint()==lab.checkpoint());
        if(k==5) check(lab.body().accepted().speed.z>1);
        // High drive, zero load, then catch the output under braking.
        lab=PegLab(k,true);
        for(int i=0;i<7;++i) lab.key('D');
        for(int i=0;i<11;++i) lab.key('L');
        for(int i=0;i<200;++i) {
            if(i==120) lab.key('B');
            if(i==160) lab.key('R');
            lab.advance();
            check(lab.body().last().depth<1e-7);
        }
    }
    {
        PegLab lab(2,true);
        lab.key('B');
        for(int i=0;i<120;++i) lab.advance();
        check(length(lab.body().accepted().speed)<1e-7);
        lab.key('B');
        for(int i=0;i<90;++i) lab.advance();
        auto initial=lab.body().accepted();
        check(initial.speed.z<-1);
        lab.key('G');
        check(lab.apart() && lab.body().accepted().speed==initial.speed);
        lab=PegLab::restore(lab.checkpoint());
        check(lab.apart() && lab.perpendicular());
        for(int i=0;i<60;++i) lab.advance();
        check(lab.body().accepted().speed.z==0);
        bool blocked=false;
        for(int i=0;i<150;++i) {
            auto data=lab.checkpoint();
            lab.key('G');
            if(lab.apart()) {check(data==lab.checkpoint());blocked=true;}
            else if(blocked) break;
            else lab.key('G');
            lab.advance();
        }
        check(blocked && !lab.apart());
        for(int i=0;i<60;++i) lab.advance();
        check(lab.body().accepted().speed.z<-1);
    }
    for(unsigned kit:{1,2,3}) {
        TrainLab lab(kit);
        lab.key('I');
        for(int i=0;i<150;++i) lab.advance();
        auto stats=lab.body().last();
        check(stats.held[0] && stats.held[1]);
        for(auto style:{Style::grid,Style::mesh}) {
            auto scene=lab.scene(style,true);
            check(scene.items.size()<49152);
        }
        auto saved=lab.checkpoint();
        lab.key('M');
        check(saved==lab.checkpoint());
        auto replay=TrainLab::restore(saved);
        for(int i=0;i<60;++i) {
            if(i==15) {lab.key('L');replay.key('L');}
            if(i==30) {lab.key('G');replay.key('G');}
            lab.advance();
            replay.advance();
            check(lab.checkpoint()==replay.checkpoint());
        }
        check(!lab.body().accepted().seated && !lab.body().last().mesh[1].tested);
        lab.key('X');
        lab.key('C');
        bool mixed=false;
        for(int i=0;i<360;++i) {
            lab.advance();
            auto q=lab.body().last();
            check(!q.held[1]);
            mixed|=q.held[0] && q.mesh[1].tested && q.mesh[1].impulses;
        }
        check(mixed);
        saved[16]^=1;
        try {TrainLab::restore(saved);check(false);}
        catch(const std::invalid_argument &) {}
    }
    for(bool adaptive:{false,true}) {
        TrainLab jam;
        if(adaptive) jam.key('I');
        jam.key('M');
        for(int i=0;i<180;++i) jam.advance();
        auto q=jam.body().last();
        check(jam.body().accepted().speed==Vec{} && q.coupled && !q.held[0] && !q.held[1]);
        check(q.middleA<0 && std::abs(q.middleA+q.middleC)<1e-9);
        jam.key('R');
        for(int i=0;i<60;++i) jam.advance();
        auto v=jam.body().accepted().speed;
        check(v.x<0 && v.y>0 && v.z<0);
    }
    for (int i=1;i<=3;++i) {
        GearLab g(i);
        for(auto style:{Style::grid,Style::mesh}) {
            auto scene=g.scene(style,g.read());
            std::cout<<"gear rig "<<i<<" triangles and boxes "<<scene.items.size()<<'\n';
            check(scene.items.size()<32768);
        }
        for(int j=0;j<87;++j) g.advance();
        g.key('G');
        g.key('L');
        check(!g.read().engaged);
        auto copy=GearLab::restore(g.checkpoint());
        for(int j=0;j<130;++j) {g.advance();copy.advance();}
        check(copy.read()==g.read());
        g.key('X');
        for(int j=0;j<400;++j) g.advance();
        g.key('G');
        check(g.read().engaged && g.read().speedB==0);
        g.key('X');
        g.key(' ');
        g.key('R');
        g.advance();
        check(g.read().speedB>0);
        check(GearLab::restore(g.checkpoint()).read()==g.read());
    }
    for(int kit=1;kit<=3;++kit) {
        GearLab g(1,true);
        g.key('0'+kit);
        g.key('M');
        g.key('M');
        g.key('C');
        g.key('L');
        check(g.solver() && g.solver()->config().clearance==.003);
        check(g.solver()->config().missingA==(3u<<(g.body().driver().teeth-2)));
        for(int i=0;i<52;++i) g.advance();
        auto saved=g.checkpoint();
        g.key('M');
        g.key('C');
        check(g.checkpoint()==saved);
        auto copy=GearLab::restore(saved);
        for(int i=0;i<70;++i) {g.advance();copy.advance();}
        check(copy.checkpoint()==g.checkpoint());
        for(auto style:{Style::grid,Style::mesh}) {
            auto count=g.scene(style,g.read()).items.size();
            check(count<32768 && count>g.scene(style,g.read(),false).items.size());
        }
        g.key('G');
        check(!g.read().engaged && GearLab::restore(g.checkpoint()).read()==g.read());
        g.key('X');
        for(int i=0;i<110;++i) g.advance();
        g.key('G');
        check(g.read().engaged && !g.read().a.omega && !g.read().speedB);
        g.key('C');
        check(g.time()==0 && g.solver()->config().clearance==.05);
        saved[19]^=1;
        try {g=GearLab::restore(saved);check(false);}
        catch(const std::invalid_argument &) {}
    }
    {
        GearLab g(1,true);
        check(!g.solver()->adaptiveEnabled());
        g.key('I');
        g.key('L');
        g.key('L');
        for(int i=0;i<120;++i) g.advance();
        check(g.solver()->last().retained);
        auto twin=GearLab::restore(g.checkpoint());
        check(twin.solver()->adaptiveEnabled());
        for(int i=0;i<60;++i) {
            if(i==20) {g.key('R');twin.key('R');}
            g.advance();
            twin.advance();
            check(g.checkpoint()==twin.checkpoint());
            if(i==0) check(twin.solver()->last().retained);
            if(i==20) check(!twin.solver()->last().retained && !twin.solver()->last().impulses);
        }
        auto prev=g.read();
        g.key('I');
        check(!g.solver()->adaptiveEnabled() && g.read()==prev);
    }
    // Check the jam under independent changes to the travel/time cap
    // and the number of segments sampling each flank.
    for(unsigned step:{1,2,4}) for(unsigned detail:{1,2,4}) {
        auto pair=GearLab(3).body();
        mechanics::ToothContact trial(pair,{0,3u<<25,step,detail});
        trial.setAdaptive(true);
        for(int i=0;i<180;++i) {
            trial.advance({{6},{0,0,2}},1./60);
            check(!trial.last().retained);
        }
        auto jam=trial.accepted().motion;
        check(!jam.a.omega && !jam.speedB && trial.last().impulses);
        auto replay=mechanics::ToothContact::restore(pair,trial.checkpoint());
        check(replay.checkpoint()==trial.checkpoint());
        for(int i=0;i<60;++i) replay.advance({{-6},{0,0,2}},1./60);
        check(replay.accepted().motion.speedB>0 && replay.accepted().motion.a.omega<0);
    }
    // The same gap can be bridged, interrupt drive or leave the next
    // tooth pushing close to radially against B. Exercise the actual presets.
    for(int kit:{1,3}) {
        GearLab g(kit,true);
        g.key('I');
        g.key('M');
        g.key('M');
        g.key('L');
        g.key('L');
        check(g.solver()->adaptiveEnabled());
        int gap=0,longest=0;
        bool started=false,recovered=false;
        for(int i=0;i<180;++i) {
            g.advance();
            auto q=g.solver()->last();
            if(q.impulses || q.retained) {started=true;recovered|=gap>=5;gap=0;}
            else if(started) longest=std::max(longest,++gap);
        }
        std::cout<<"kit "<<kit<<" longest "<<longest<<" B "<<g.read().speedB<<" J "<<g.solver()->last().impulses
                 <<" arm "<<g.solver()->last().armB<<std::endl;
        check(longest>=5 && recovered);
        if(kit==1) check(g.read().speedB<-2);
        else {
            auto q=g.solver()->last();
            check(!g.read().speedB && !g.read().a.omega && q.impulses && std::abs(q.armB)<.01);
            g.key('R');
            for(int j=0;j<60;++j) g.advance();
            check(g.read().speedB>0 && g.read().a.omega<0);
        }
    }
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
            check(scene.items.size()<32768);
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
