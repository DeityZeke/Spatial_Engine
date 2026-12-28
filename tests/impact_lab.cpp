#include "impact_lab.hpp"
#include "runout.hpp"
#include <source_location>
#include <string>

using namespace clearing;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("impact lab line "+std::to_string(loc.line()));
}
void movingStock() {
    ImpactLab lab;
    lab.key('0');
    for(unsigned preset=0;preset<3;++preset) {
        auto &fixture=*lab.moving();
        check(fixture.preset()==preset && !fixture.split());
        auto start=fixture.motion().centre(1);
        constexpr double balance=(-.03125*1.1875*600+.59375*.0625*7850)/(1.1875*600+.0625*7850);
        check(std::abs(start.x-balance)<1e-12);
        double before=fixture.motion().kinetic();
        for(int i=0;i<15;++i) lab.advance();
        if(preset==1) check(fixture.report().reused==1);
        check(length(fixture.motion().centre(1)-start)<1e-10);
        lab.key('X');
        for(int i=0;i<7;++i) lab.advance();
        auto descent=fixture.motion().velocity(1);
        check(descent.y<0);
        lab.key('B');
        lab.key('\t');
        check(fixture.split() && !fixture.supported() && lab.selected()==1);
        check(fixture.motion().velocity(2).y==descent.y);
        auto saved=lab.checkpoint();
        auto copy=ImpactLab::restore(saved);
        check(copy.checkpoint()==saved);
        saved.back()^=1;
        try {ImpactLab::restore(saved);check(false);} catch(const std::invalid_argument &) {}
        for(unsigned i=0;i<2;++i) {
            for(auto style:{Style::grid,Style::mesh}) {
                auto shown=lab.scene(style,true);
                check(shown.items.size()<32768 && shown.items.size()>lab.scene(style,false).items.size());
                for(unsigned id:{1u,2u}) {
                    auto centre=fixture.motion().centre(id);
                    auto hit=shown.first(centre+Vec{0,.3,0},{0,-1,0},.3);
                    check(hit.closestKnown && hit.closestKnown->metres>.17 && hit.closestKnown->metres<.21);
                }
            }
            while(!lab.resting()) {lab.advance();copy.advance();}
        }
        check(lab.checkpoint()==copy.checkpoint());
        auto &m=fixture.motion();
        check(std::abs(m.centre(2).y-.21875)<1e-8);
        check(std::abs(before-m.kinetic())<1e-8);
        check(std::abs(lab.lossJ()-.75*9.81*(m.mass(1).kg+m.mass(2).kg))<1e-8);
        lab.key('K');
    }
    lab.key('9');
    check(lab.rolling() && !lab.moving());
}
void rolling() {
    using Rig=examples::RollingRig;
    ImpactLab lab;
    lab.key('9');
    check(lab.rolling());
    for(unsigned grip=0;grip<3;++grip) {
        for(unsigned launch=0;launch<4;++launch) {
            check(lab.grip()==grip && lab.preset()==launch);
            lab.key('\t');
            auto initial=lab.bodies();
            lab.key('J');
            check(std::max(lab.travel(0),lab.travel(1))>=1);
            if(launch==0 && grip<2) check(lab.travel(1)<1);
            auto copy=ImpactLab::restore(lab.checkpoint());
            check(copy.checkpoint()==lab.checkpoint());
            while(!lab.resting()) {lab.advance();copy.advance();}
            check(copy.resting() && copy.frictionJ()==lab.frictionJ());
            double residual=lab.lossJ();
            for(unsigned i=0;i<2;++i) {
                auto &b=lab.bodies()[i];
                check(b.checkpoint()==copy.bodies()[i].checkpoint());
                check(std::abs(b.time-1)<1e-12 && lab.travel(i)<2.5);
                residual+=b.kinetic()-initial[i].kinetic()+9.81*(b.pose.origin.y-initial[i].pose.origin.y);
            }
            check(std::abs(residual)<1e-9);
            check(std::abs(lab.bodies()[0].omega().z-Rig::spin[launch])<1e-10);
            if(!grip) {
                check(std::abs(lab.slip(1))<1e-9);
                if(launch) check(lab.frictionJ()>.01);
                else {
                    check(std::abs(lab.travel(1)/lab.travel(0)-5./7)<1e-10);
                    check(std::abs(lab.frictionJ())<1e-10);
                }
            } else if(grip==1) check(lab.slip(1)>.1);
            else check(std::abs(lab.travel(0)-lab.travel(1))<1e-10 && !lab.frictionJ());
            for(auto style:{Style::grid,Style::mesh})
                check(lab.scene(style,true).items.size()<32768);
            lab.key('K');
        }
        lab.key('E');
    }
    for(auto field:{3u,4u,2u,61u}) {
        records::Writer w;
        w.put(0x34504d49);
        for(auto n:{3u,4u,2u,61u}) w.put(n==field?n:0);
        records::seal(w);
        try {ImpactLab::restore(w.data);check(false);} catch(const std::invalid_argument &) {}
    }
    lab.key('8');
    check(lab.ramps() && lab.releaseCm()==55);
}
void ramps() {
    using Track=spatial::examples::Runout;
    ImpactLab lab;
    lab.key('8');
    for(auto expected:{"Ramp edge","Tray","Ramp face"}) {
        lab.key('J');
        check(std::string(lab.landing())==expected);
        auto saved=lab.checkpoint();
        auto copy=ImpactLab::restore(saved);
        check(saved==copy.checkpoint() && std::string(copy.landing())==expected);
        for(auto style:{Style::grid,Style::mesh}) {
            auto shown=lab.scene(style,true);
            check(shown.items.size()<32768 && shown.items.size()>lab.scene(style,false).items.size());
        }
        while(!lab.resting()) {lab.advance();copy.advance();}
        for(unsigned i=0;i<3;++i) check(lab.bodies()[i].checkpoint()==copy.bodies()[i].checkpoint());
        if(expected==std::string("Ramp face")) check(lab.bodies()[0].pose.origin.x<0);
        if(expected==std::string("Tray")) check(lab.bodies()[0].pose.origin.x>0);
        lab.key('K');
    }
    // Starts on either side of the two transitions from the ballistic control.
    for(auto cm:{43u,44u,86u,87u}) {
        ImpactLab near(8,0,cm);
        near.key('J');
        check(std::string(near.landing())==(cm==43?"Ramp face":cm==87?"Tray":"Ramp edge"));
    }
    // Probe every selectable start, including grazing and near-balanced edge
    // contacts. Remove the lower ramp before, during and after contact.
    for(unsigned cm=10;cm<=105;++cm) {
        for(int remove:{-1,0,37,57,71}) {
            ImpactLab trial(8,0,cm);
            auto total=[&] {
                double e=trial.lossJ();
                for(auto &b:trial.bodies()) e+=b.kinetic()+9.81*b.mass()*b.pose.origin.y;
                return e;
            };
            auto energy=total();
            for(int i=0;!trial.resting();++i) {
                if(i==remove) {
                    trial.key('X');
                    check(!trial.receiver() && trial.pending());
                    if(cm==55) trial=ImpactLab::restore(trial.checkpoint());
                }
                trial.advance();
                for(auto &b:trial.bodies()) {
                    check(b.pose.origin.y>=Track::floor+Track::radius-1e-8);
                    check(std::abs(b.pose.origin.x)<=Track::end-Track::radius+1e-8);
                }
            }
            check(std::abs(total()-energy)<1e-7);
            if(remove==0) check(std::string(trial.landing())=="Tray");
        }
    }
    lab.key('A');
    check(lab.releaseCm()==54);
    lab.key('D');
    check(lab.releaseCm()==55);
    auto saved=lab.checkpoint();
    saved[4]=0;
    try {ImpactLab::restore(saved);check(false);} catch(const std::invalid_argument &) {}
}
}
int main() {
    movingStock();
    rolling();
    ramps();
    for(bool baseFirst:{false,true}) {
        ImpactLab columns(7);
        check(std::abs(columns.supportN()-29.43)<1e-7);
        columns.advance();
        check(columns.report().active==0 && columns.report().dormant==12);
        columns.key(baseFirst?'X':'K');
        auto replay=ImpactLab::restore(columns.checkpoint());
        check(replay.pending());
        for(int k=0;k<90;++k) {
            if(k==40) {columns.key(baseFirst?'K':'X');replay.key(baseFirst?'K':'X');}
            columns.advance();
            replay.advance();
            if(!k) check(columns.report().active==(baseFirst?3u:1u));
            if(k==45) replay=ImpactLab::restore(columns.checkpoint());
            check(columns.checkpoint()==replay.checkpoint() && columns.latestWake()==replay.latestWake());
            for(size_t i=0;i<12;++i) {
                check(columns.bodies()[i].checkpoint()==replay.bodies()[i].checkpoint());
                if(i/4!=1) check(columns.bodies()[i].velocity==Vec{});
            }
        }
        check(columns.latestWake()==4 && !columns.report().active);
        check(std::abs(columns.supportN()-39.24)<1e-7);
        columns.key('\t');
        check(columns.selected()==8);
        for(auto style:{Style::grid,Style::mesh}) check(columns.scene(style,true).items.size()<32768);
        columns.key('R');
        check(columns.checkpoint()==ImpactLab(7).checkpoint());
    }
    // Compare the shared domain fixture with the original analytical
    // half-space control, including the interior rail edit and the tap.
    for(bool open:{false,true}) for(bool tap:{false,true}) {
        ImpactLab trial(6);
        if(open) trial.key('X');
        if(tap) trial.key('K');
        auto reference=trial.bodies();
        double width=open?.95:.33;
        std::array<mechanics::BallPlane,5> boundaries{{{{0,1,0},.34},
            {{1,0,0},-width},{{-1,0,0},-width},{{0,0,1},-width},{{0,0,-1},-width}}};
        for(int tick=0;tick<240;++tick) {
            trial.advance();
            for(int j=0;j<4;++j)
                mechanics::settleBalls(reference,1./240,{0,-9.81,0},boundaries);
            for(size_t i=0;i<reference.size();++i)
                check(reference[i].checkpoint()==trial.bodies()[i].checkpoint());
        }
    }
    ImpactLab pile(6);
    for(int i=0;i<30;++i) pile.advance();
    check(pile.supported() && pile.bodies().back().velocity==Vec{});
    for(auto style:{Style::grid,Style::mesh})
        check(pile.scene(style,true).items.size()<32768);
    pile.key('X');
    pile.advance();
    check(pile.open() && pile.bodies().back().velocity.y<0);
    auto copy=ImpactLab::restore(pile.checkpoint());
    for(int i=0;i<240;++i) {pile.advance();copy.advance();}
    check(pile.checkpoint()==copy.checkpoint() && pile.lossJ()>0);
    // With exact symmetry the top ball comes to rest on the central
    // bottom one. A small lateral impulse breaks that balance.
    check(pile.supported() && std::abs(pile.bodies().back().pose.origin.y-.67)<1e-8);
    check(std::abs(pile.lossJ()-9.81*(6*std::sqrt(2.)*.11-.22))<1e-8);
    for(size_t i=0;i<pile.bodies().size();++i) {
        auto &b=pile.bodies()[i];
        check(b.checkpoint()==copy.bodies()[i].checkpoint());
        check(b.pose.origin.y>=ImpactLab::floorHeight+b.size.x-1e-9);
        for(auto &p:pile.bodies()) if(p.id!=b.id)
            check(length(p.pose.origin-b.pose.origin)>=2*b.size.x-1e-9);
    }
    for(bool open:{false,true}) {
        ImpactLab tap(6);
        tap.key('K');
        if(open) tap.key('X');
        check(std::abs(tap.bodies().back().velocity.x-.12)<1e-10);
        while(!tap.resting()) tap.advance();
        auto restored=ImpactLab::restore(tap.checkpoint());
        check(restored.bodies().back().checkpoint()==tap.bodies().back().checkpoint());
        if(open) {
            check(tap.bodies().back().pose.origin.y<.451);
            double energy=tap.lossJ();
            for(auto &b:tap.bodies()) energy+=b.kinetic()+9.81*(b.pose.origin.y-.45);
            check(std::abs(energy-9.81*6*std::sqrt(2.)*.11-.5*.12*.12)<1e-8);
        }
    }
    for(unsigned surface=0;surface<3;++surface) for(unsigned kit=1;kit<=5;++kit) {
        ImpactLab lab(kit,surface);
        double initial=0;
        for(auto &b:lab.bodies()) initial+=b.kinetic();
        lab.key('J');
        check(lab.hits()>0 && !lab.resting());
        lab.key('\t');
        auto saved=lab.checkpoint();
        auto other=ImpactLab::restore(saved);
        for(int i=0;i<90;++i) {lab.advance();other.advance();}
        check(lab.resting() && lab.checkpoint()==other.checkpoint());
        double energy=lab.lossJ();
        for(size_t i=0;i<lab.bodies().size();++i) {
            auto &b=lab.bodies()[i];
            energy+=b.kinetic();
            check(b.checkpoint()==other.bodies()[i].checkpoint());
        }
        check(std::abs(initial-energy)<1e-9);
        switch(kit) {
        case 1: check(lab.hits()==2 && lab.islands()==1 && length(lab.bodies()[1].velocity)<1e-9);break;
        case 2: check(lab.hits()==5 && lab.islands()==1 && lab.largestIsland()==6);break;
        case 3: check(lab.hits()==5 && lab.islands()==5 && lab.largestIsland()==2);break;
        case 4: check(lab.hits()==4 && lab.largestIsland()==5 && lab.bodies()[3].velocity.z>0);break;
        case 5: check(lab.hits()==10 && lab.islands()==6 && lab.largestIsland()==6);break;
        }
        if(!surface && kit==5) {
            check(std::abs(lab.bodies()[5].velocity.x-.8/3)<1e-10);
            check(std::abs(lab.bodies()[11].velocity.x-.8)<1e-10);
        }
        if(!surface) for(auto style:{Style::grid,Style::mesh}) {
            auto visible=lab.scene(style,true);
            check(visible.items.size()<32768 && lab.scene(style,false).items.size()<visible.items.size());
        }
        saved[8]^=1;
        try {ImpactLab::restore(saved);check(false);} catch(const std::invalid_argument &) {}
        lab.key('R');
        check(!lab.hits() && !lab.resting());
    }
}
