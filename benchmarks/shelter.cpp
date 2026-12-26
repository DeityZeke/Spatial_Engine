#include "../tests/shelter_fixture.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
using namespace shelter_fixture;
namespace {
using Clock=std::chrono::steady_clock;
constexpr Variant modes[]{Variant::reference,Variant::global,Variant::candidate};
constexpr const char *names[]{"indexed","global","experimental"};

void run(int pass,Variant mode,Layout scene) {
    Trial trial(mode,scene);
    auto &air=trial.air;
    auto &field=air.air();
    for(auto phase:script) {
        std::vector<double> us(phase.ticks);
        size_t operators=0,solves=0,direct=0,shared=0,holds=0,settled=0,deferred=0,changes=0;
        size_t invalidated=0,peak=0,retained=0;
        double flow=0;
        for(auto &time:us) {
            auto start=Clock::now();
            auto w=trial.tick(phase);
            time=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            trial.audit(w);
            auto &s=w.air;
            operators+=s.operators;
            solves+=s.solves;
            direct+=s.directSolves;
            shared+=s.sharedProjections;
            holds+=s.holds;
            settled+=s.settledTiles;
            deferred+=s.deferredTiles;
            changes+=s.panelChanges;
            invalidated+=s.invalidated;
            peak=std::max(peak,s.cells);
            retained+=s.retainedInputs;
            flow+=field.flux(flue,1);
        }
        auto first=us.front();
        std::sort(us.begin(),us.end());
        std::cout<<pass<<','<<names[int(mode)]<<','<<(scene==Layout::mixed?"mixed":scene==Layout::remote?"remote":"cabin")
            <<','<<phase.name<<','<<phase.ticks<<','<<std::accumulate(us.begin(),us.end(),0.)/us.size()
            <<','<<first<<','<<us[(95*us.size()-1)/100]<<','<<us.back()<<','<<operators<<','<<solves
            <<','<<direct<<','<<shared<<','<<holds<<','<<deferred<<','<<settled<<','<<invalidated
            <<','<<changes<<','<<peak<<','<<retained<<','<<flow/us.size()<<','<<12+field.at(source).joules/150
            <<','<<air.oxygen(source)<<','<<field.at({3.25,1.25,3.25}).smoke/.125<<','<<trial.lining.stored()
            <<','<<12+field.at(site(0)).joules/150<<','<<air.oxygen(site(0))<<','<<trial.heat<<','<<trial.smoke
            <<','<<trial.oxygen<<','<<trial.burnt<<','<<trial.errorJ<<','<<trial.errorG<<','<<trial.errorO
            <<','<<trial.errorKg<<std::endl;
    }
}
}
int main() {
    std::cout<<"pass,mode,scene,phase,ticks,mean_us,first_us,p95_us,max_us,operators,solves,direct,shared,holds,"
               "deferred_tiles,settled_tiles,invalidations,panel_changes,peak_tiles,retained_inputs,shaft_m3_s,"
               "hearth_C,hearth_O2,upper_g_m3,wall_J,remote_C,remote_O2,net_J,soot_g,missing_m3,burnt_kg,"
               "error_J,error_g,error_m3,error_kg\n"<<std::setprecision(12);
    for(int pass=0;pass<3;++pass)
        for(int i=0;i<3;++i) run(pass+1,modes[(i+pass)%3],Layout::mixed);
    for(auto scene:{Layout::cabin,Layout::remote}) run(1,Variant::candidate,scene);
}
