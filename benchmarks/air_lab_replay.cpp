#include "../tests/air_lab_fixture.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
using namespace lab_replay;
namespace {
using Clock=std::chrono::steady_clock;
constexpr const char *names[]{"series","control","indexed","experimental"};
void run(Style style,History history) {
    Replay lab(style);
    std::optional<Replay> resumed;
    std::optional<AirMaterials> warm;
    std::shared_ptr<const AirPanels> panels;
    CombustionAir blank(6,6,world);
    std::optional<CombustionAir> insulated;
    double wallStart=0,wallExport=0;
    for(auto phase:script) {
        lab.edit(phase);
        if(resumed) resumed->edit(phase);
        if(std::string_view(phase.name)=="purge") {
            auto &wall=lab.experimental.lining;
            warm=wall.solids;
            wallStart=warm->stored();
            insulated=lab.experimental.gas;
            panels=wall.policy.panels;
        }
        double pair=0,reference=0,trial=0;
        double wallFlow=0;
        std::array<double,4> shaft{};
        for(int i=1;i<=phase.ticks;++i) {
            auto t=Clock::now();
            lab.lab.step();
            auto a=Clock::now();
            lab.indexed.step(phase.wind);
            auto b=Clock::now();
            lab.experimental.step(phase.wind);
            auto c=Clock::now();
            pair+=std::chrono::duration<double,std::micro>(a-t).count();
            reference+=std::chrono::duration<double,std::micro>(b-a).count();
            trial+=std::chrono::duration<double,std::micro>(c-b).count();
            lab.audit();
            if(resumed) {resumed->step();resumed->audit();}
            lab.lab.view=AirView::series;
            shaft[0]+=lab.lab.lift();
            lab.lab.view=AirView::control;
            shaft[1]+=lab.lab.lift();
            shaft[2]+=Branch::lift(lab.indexed.gas);
            shaft[3]+=Branch::lift(lab.experimental.gas);
            if(warm) {
                wallExport+=blank.advance(0,panels,&*warm).air.exported.joules;
                check(std::abs(blank.air().inventory().joules+warm->stored()+wallExport-wallStart)<.001);
                wallFlow=Branch::lift(blank);
                insulated->advance(0,panels);
            }
            if(resumed && history==History::pressure) {
                for(auto [live,reloaded]:{std::pair{&lab.indexed,&resumed->indexed},
                                          std::pair{&lab.experimental,&resumed->experimental}}) {
                    check(live->gas.air().inventory()==reloaded->gas.air().inventory());
                    check(live->gas.deficit()==reloaded->gas.deficit());
                    check(live->lining.solids.stored()==reloaded->lining.solids.stored());
                    check(live->gas.sources()[0].burner.fuel==reloaded->gas.sources()[0].burner.fuel);
                    check(Branch::lift(live->gas)==Branch::lift(reloaded->gas));
                }
            }
            std::optional<Replay> restored;
            size_t bytes=0;
            auto stage=std::string_view(phase.name);
            if((stage=="seal" && i==2500) || (stage=="purge" && i==37) ||
               (stage=="reverse" && i==100) || (stage=="relight" && i==100)) {
                auto file=(resumed?*resumed:lab).checkpoint(history);
                bytes=file.size();
                restored.emplace(Replay::restore(style,file));
                check(restored->checkpoint(history)==file);
            }
            if(i==1 || i%20==0 || bytes || (stage=="purge" && i==38)) for(int mode=0;mode<4;++mode) {
                auto v=lab.sample(mode),r=resumed?resumed->sample(mode):v;
                auto delta=r.shaft-v.shaft;
                if(mode<2) check(r.temp==v.temp && r.soot==v.soot && r.wall==v.wall && r.wood==v.wood && !delta);
                std::cout<<(style==Style::grid?"grid":"mesh")<<','<<names[mode]<<','<<phase.name<<','
                    <<i<<','<<lab.lab.air.ticks<<','<<v.temp<<','<<v.oxygen<<','<<v.upper<<','<<v.room<<','
                    <<v.soot<<','<<v.shaft<<','<<shaft[mode]/i<<','<<v.wall<<','<<v.wood<<','<<v.fire<<','
                    <<v.gasJ<<','<<v.exportJ<<','<<v.core<<','<<(mode<2?pair:mode==2?reference:trial)/i<<','
                    <<bytes<<','<<r.temp-v.temp<<','<<r.oxygen-v.oxygen<<','<<r.room-v.room<<','<<r.soot-v.soot
                    <<','<<delta<<','<<r.wall-v.wall<<','<<r.wood-v.wood<<','<<r.gasJ-v.gasJ<<','
                    <<(mode==3 && warm?wallFlow:0)<<','<<(mode==3 && warm?warm->stored():0)
                    <<','<<(mode==3 && insulated?Branch::lift(*insulated):0)<<'\n';
            }
            if(restored) resumed=std::move(restored);
        }
        std::cout.flush();
    }
}
}
int main(int argc,char **argv) {
    std::cout<<"style,model,phase,step,tick,C,O2,upper_g_m3,room_g,soot_g,shaft_m3_s,mean_shaft,wall_J,wood_kg,"
               "power_W,gas_J,export_J,core_C,mean_us,checkpoint_bytes,restart_C,restart_O2,restart_room_g,"
               "restart_soot_g,restart_shaft,restart_wall_J,restart_wood_kg,restart_gas_J,wall_only_shaft,wall_only_J,insulated_shaft\n"
             <<std::setprecision(13);
    try {
        std::string_view style=argc>1?argv[1]:"grid",history=argc>2?argv[2]:"pressure";
        check(argc<=3 && (style=="grid" || style=="mesh") && (history=="physical" || history=="pressure"));
        run(style=="mesh"?Style::mesh:Style::grid,history=="physical"?History::physical:History::pressure);
    }
    catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
