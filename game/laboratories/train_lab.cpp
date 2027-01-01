#include "train_lab.hpp"

namespace clearing {
using namespace mechanics;
namespace {
TrainRig layout(unsigned kit,unsigned damage) {
    records::valid(kit>=1 && kit<=3 && damage<=2);
    unsigned n=kit==1?18:kit==2?22:27;
    double module=3./128,dx=module*(18+n)/2;
    auto gear=[&](unsigned id,unsigned teeth,double x) {
        Mount mount{id,{{x,.42,0}},1,3,.84,.035,7870,{{{2,-.0625,.08},{3,.2265625,.08}}}};
        return Gear{mount,4,3,teeth,module,-.328125,.046875,7870};
    };
    TrainRig r{{gear(1,18,-dx),gear(2,n,0),gear(3,18,dx)},{},.140625};
    // Cut adjacent slots near the B-C contact zone at assembly.
    if(damage==1) r.cut[1]=3u<<((n+1)/2);
    if(damage==2) r.cut[2]=3u<<((n-1)/2-2);
    return r;
}
}
TrainLab::TrainLab(unsigned k,unsigned d):kit(k),damage(d),train(layout(k,d)) {}

const char *TrainLab::key(int key) {
    if((key>='1' && key<='3') || key=='M' || key=='C') {
        if(train.accepted().speed!=Vec{}) return "X   Stop all shafts before refitting";
        bool adaptive=train.adaptiveEnabled();
        unsigned cut=key=='M'?1:key=='C'?2:0;
        *this=cut?TrainLab(kit,damage==cut?0:cut):TrainLab(key-'0');
        train.setAdaptive(adaptive);
        return "Fresh train   /   P  Run";
    }
    switch(key) {
    case 'G': {
        bool seat=!train.accepted().seated;
        if(!train.insert(seat)) return "Obstructed   /   X  Stop, then G";
        return seat?"Output installed":"Output slid clear";
    }
    case 'I':
        train.setAdaptive(!train.adaptiveEnabled());
        return train.adaptiveEnabled()?"Adaptive contacts":"Full geometry";
    case ' ': controls.drive=controls.drive?0:torque; break;
    case 'A': case 'D': case 'R':
        torque=key=='R'?-torque:(torque<0?-1:1)*std::clamp(std::abs(torque)+(key=='A'?-1:1),1,12);
        if(controls.drive) controls.drive=torque;
        break;
    case 'L': controls.load=std::fmod(controls.load+1,13.); break;
    case 'J': case 'K': controls.brake=std::clamp(controls.brake+(key=='J'?-1:1),0.,20.); break;
    case 'B': controls.brake=controls.brake?0:20;break;
    case 'X': controls.drive=0;train.stop();return "Stopped   /   Space  Drive";
    }
    return nullptr;
}

save::Bytes TrainLab::checkpoint() const {
    records::Writer w;
    w.put(0x31424c54);
    for(auto n:{kit,damage,unsigned(torque+12),unsigned(controls.drive!=0),unsigned(controls.load),
                unsigned(controls.brake)}) w.put(n);
    auto bytes=train.checkpoint();
    w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
TrainLab TrainLab::restore(records::View data) {
    records::valid(data.size()>4);
    records::Reader r{data.first(data.size()-4)};
    records::valid(records::Reader{data.last(4)}.get()==records::checksum(r.rest) && r.get()==0x31424c54);
    unsigned k=r.get(),d=r.get();
    TrainLab lab(k,d);
    unsigned t=r.get(),on=r.get(),load=r.get(),brake=r.get();
    records::valid(t<=24 && t!=12 && on<=1 && load<=12 && brake<=20);
    lab.torque=int(t)-12;
    lab.controls={on?double(lab.torque):0.,double(load),double(brake)};
    lab.train=GearTrain::restore(lab.train.recipe(),r.rest);
    return lab;
}
} // namespace clearing
