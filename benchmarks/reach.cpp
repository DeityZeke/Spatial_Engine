#include "../examples/river_reach.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using namespace spatial;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point t) {
    return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}
void trial(int pass,std::string_view run) {
    auto site=reach::site;
    site.reach->momentum=run!="head";
    Geology g;
    auto start=Clock::now();
    TerrainWater t(g,site);
    double certify=us(start);
    records::valid(t.transfer(0,19000));
    if(run=="primed")records::valid(t.transfer(1,3000,TerrainWater::Port::receiver));
    if(run=="sparse"){t.reduce(0,true);t.reduce(1,true);}
    auto work=[&](reach::Plan plan,bool back=false) {
        auto cuts=reach::work(g,plan,back);
        auto begin=Clock::now();
        records::valid(t.editBatch(g,g.revision(),cuts,back));
        return us(begin);
    };
    double edit=work(reach::Plan::channel);
    double update=0,peak=0,against=0,low=0,kg=0,joules=0;
    int arrival=0,spill=0;
    const auto a=reach::index(-881,19),b=a+site.width;
    for(int tick=1;tick<=1440;++tick) {
        if(run=="dam" || run=="divert") {
            if(tick==241)edit=work(reach::Plan::barrier,true);
            if(tick==361)edit=run=="dam"?work(reach::Plan::barrier):work(reach::Plan::bypass);
        }
        double rise=t.level(b)-t.level(a);
        start=Clock::now();
        t.advance();
        double cost=us(start);
        update+=cost;
        peak=std::max(peak,cost);
        auto s=t.balance();
        if(!arrival && s.receiver>=1)arrival=tick;
        if(!spill && s.overflow>=1)spill=tick;
        kg=std::max(kg,std::abs(s.kgError));
        joules=std::max(joules,std::abs(s.jouleError));
        double q=0;
        for(auto f:t.flows()) {
            if(f.from==a && f.to==b)q=f.m3s;
            if(f.to==a && f.from==b)q=-f.m3s;
        }
        if(q*rise>0 && std::abs(rise)>.0001)against=std::max(against,std::abs(q));
        low=std::min(low,q);
        if(tick%60)continue;
        std::cout<<pass<<','<<run<<','<<tick/60<<','<<certify<<','<<edit<<','<<update/60<<','<<peak<<','
                 <<s.source<<','<<s.reach<<','<<s.receiver<<','<<s.overflow<<','<<s.flight<<','<<s.collected<<','
                 <<s.netOutM3s<<','<<q<<','<<s.intoReceiverM3s<<','<<s.intoOverflowM3s<<','
                 <<t.level(a)<<','<<t.level(b)<<','<<t.momentum(a).z<<','<<low<<','<<against<<','
                 <<arrival<<','<<spill<<','<<kg<<','<<joules<<','<<t.currentBytes()<<','<<t.storageBytes()<<','
                 <<records::checksum(t.checkpoint(g))<<'\n';
        peak=update=edit=0;
    }
}
}
int main() {
    std::cout<<"pass,run,second,discover_us,earthwork_us,mean_us,peak_us,upper_kg,reach_kg,lower_kg,west_kg,"
               "flight_kg,export_kg,out_m3s,mid_m3s,lower_m3s,west_m3s,stage19,stage20,momentum19,min_mid,uphill_peak,"
               "first_lower_kg_tick,first_west_kg_tick,max_kg_error,max_J_error,current_B,water_B,checkpoint\n"
             <<std::setprecision(11);
    for(int pass=1;pass<=3;++pass)
        for(auto run:{"head","current","primed","dam","divert","sparse"})trial(pass,run);
}
