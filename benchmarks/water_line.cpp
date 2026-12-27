#include "water_line.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>

using namespace spatial;
namespace {
Liquid water(double kg,double c) {return {kg,4180*c*kg};}
struct Result {
    double left{},right{},heat{},loss{},gross{},net{},maxKg{},maxJ{},us{};
    unsigned runs{};
};
Result measure(unsigned trial,unsigned subdivision) {
    Bore b{2,.15,.004};
    double area=trial==1?0.:.16;
    WaterLine line(b,{area,160,water(140,65)},{area,160,water(20,12)},{water(b.capacityKg(),12)});
    auto total=[&]{
        auto x=line.inventory();
        for(auto i:{0,1}) x.add(line.tank(i).water);
        return x;
    };
    auto initial=total();
    Result r;
    for(int sec=0;sec<30;++sec) {
        auto start=std::chrono::steady_clock::now();
        if(!sec) line.control(1,trial==1?.5:0.);
        if(trial==2) {
            if(sec==3) line.control(0,0);
            if(sec==4) line.control(.5,-1);
            if(sec==7) line.control(1,0);
        }
        for(unsigned j=0;j<subdivision;++j) {
            auto q=line.advance(1./subdivision);
            r.loss+=q.headLossJ;
            r.gross+=std::abs(q.signedKg);
            r.net+=q.signedKg;
            r.runs=std::max(r.runs,unsigned(line.contents().size()));
        }
        r.us+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        auto current=total();
        r.maxKg=std::max(r.maxKg,std::abs(current.kg-initial.kg));
        r.maxJ=std::max(r.maxJ,std::abs(current.joules-initial.joules));
    }
    r.left=line.tank(0).water.kg;
    r.right=line.tank(1).water.kg;
    r.heat=line.tank(1).water.joules;
    return r;
}
}
int main() {
    std::puts("trial,hz,repeat,us_30s,left_kg,right_kg,right_J,head_loss_J,gross_kg,net_kg,peak_runs,max_kg_error,max_J_error");
    const char *names[]={"balance","regulated","reversal"};
    for(unsigned k=0;k<3;++k) {
        auto ref=measure(k,240);
        for(unsigned n:{1,60,240}) {
            measure(k,n);
            for(int rep=1;rep<=5;++rep) {
                auto r=measure(k,n);
                if(r.maxKg>1e-8 || r.maxJ>.002 || std::abs(r.right-ref.right)>1e-7 ||
                   std::abs(r.heat-ref.heat)>.002 || std::abs(r.loss-ref.loss)>1e-6 ||
                   std::abs(r.gross-ref.gross)>1e-7) return 1;
                std::printf("%s,%u,%d,%.3f,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%u,%.6g,%.6g\n",
                    names[k],n,rep,r.us,r.left,r.right,r.heat,r.loss,r.gross,r.net,r.runs,r.maxKg,r.maxJ);
            }
        }
    }
}
