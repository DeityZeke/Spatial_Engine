#include "activation_fixture.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using namespace spatial::examples::activity;
using Clock=std::chrono::steady_clock;
constexpr unsigned population=10000;

void check(bool yes) {
    if(!yes) throw std::runtime_error("staging trial mismatch");
}
void run(unsigned removed,unsigned repeat) {
    Stand stand(population);
    MaterialActivity packet(stock(population));
    check(packet.advance(1000,stand.fixed,stand.log).qualified==population);
    if(removed) stand.drop(removed);
    else {
        // All support evidence invalidated, with no actual loss of support.
        std::vector<spatial::Domain> same;
        for(unsigned i=0;i<population;++i) same.push_back(stand.fixed->get(deck+i));
        stand.edit(same);
    }
    double kg=packet.body(1).mass(1).kg;
    double impulse=0,loss=0;
    for(unsigned tick=1;tick<=26;++tick) {
        MaterialActivity::Timing split;
        auto start=Clock::now();
        auto q=packet.advance(1000,stand.fixed,stand.log,{}, {},&split);
        auto us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        unsigned expected=removed?(tick<=25?removed:0):(tick==1?population:0);
        check(q.evaluated==expected && q.solved==(tick<=24?removed:0) &&
              q.impacts==(tick==24?removed:0) && packet.time(1).physical==(tick+1)*1000);
        impulse+=q.normalImpulse;
        loss+=q.lossJ;
        if(tick==1 || tick==12 || tick>=24) {
            std::cout<<removed<<','<<repeat<<','<<tick<<','<<q.solved<<','<<q.qualified<<','
                <<q.impacts<<','<<split.discoveryUs<<','<<split.solveUs<<','<<split.publicationUs<<','
                <<us<<','<<sizeof(MovingMaterial)<<'\n';
        }
    }
    check(std::abs(impulse-population*kg*9.81*26/60.)<1e-6);
    check(std::abs(loss-removed*kg*height*9.81)<1e-6);
    for(unsigned id=1;id<=population;++id) {
        auto &body=packet.body(id);
        check(packet.time(id).sleeping && body.velocity(id)==spatial::Vec{});
        check(std::abs(body.stock().solid().body.pose().origin.y-(id<=removed?0:height))<1e-10);
    }
}
}
int main() {
    std::cout<<std::setprecision(10)
        <<"removed,repeat,tick,solved,qualified,impacts,discovery_us,solve_us,publish_us,advance_us,moving_material_B\n";
    for(unsigned i=1;i<=3;++i) for(unsigned n:{1,100,0,10000}) run(n,i);
}
