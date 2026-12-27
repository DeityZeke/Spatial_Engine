#include "lever_lab.hpp"
#include <cstdio>

using namespace clearing;
int main() {
    std::puts("trial,hz,t_s,left_kg,right_kg,line_kg,angle_rad,omega_rad_s,head_m,signed_kg_s,work_J,stop_loss_J,flow_loss_J,total_energy_J,max_abs_error_J,rest");
    for(bool reverse:{false,true}) for(int hz:{30,60,240,960}) {
        LeverLab lever(10);
        double start=lever.potential(),worst=0;
        for(int i=0;i<8*hz;++i) {
            if(i==hz) lever.key(' ');
            if(reverse && i==4*hz) lever.key('D');
            if(reverse && i==6*hz) lever.key('X');
            lever.advance(1./hz);
            auto &w=*lever.line();
            auto &b=lever.body();
            double energy=b.kinetic()+lever.potential();
            double err=energy-start+lever.loss()+lever.hydraulicLoss()-lever.work();
            worst=std::max(worst,std::abs(err));
            if(worst>1e-7 || std::abs(w.tank(0).water.kg+w.tank(1).water.kg-4)>1e-10 ||
               std::abs(w.inventory().kg-w.bore().capacityKg())>1e-10) return 1;
            if((i+1)%(hz/2)) continue;
            std::printf("%s,%d,%.1f,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.6g,%d\n",
                reverse?"reverse":"gravity",hz,(i+1.)/hz,w.tank(0).water.kg,w.tank(1).water.kg,
                w.inventory().kg,b.state().angle,b.state().omega,w.head(),w.rate(),lever.work(),
                lever.loss(),lever.hydraulicLoss(),energy,worst,int(lever.resting()));
        }
        if(!lever.resting() || lever.body().state().angle!=(reverse?-.25:.25)) return 1;
    }
}
