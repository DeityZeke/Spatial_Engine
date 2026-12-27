#include "gear_lab.hpp"

namespace clearing {
using namespace mechanics;
namespace {
GearPair buildPair(unsigned kit) {
    records::valid(kit>=1 && kit<=3);
    unsigned a=kit==1?18:kit==2?22:27,b=kit==1?27:kit==2?22:18;
    double module=3./128;
    auto gear=[&](unsigned id,unsigned teeth,double x) {
        Mount mount{id,{{x,.42,0}},1,3,.84,.035,7870,{{{2,-.0625,.08},{3,.2265625,.08}}}};
        return Gear{mount,4,3,teeth,module,-.328125,.046875,7870};
    };
    double half=(a+b)*module*.25;
    return GearPair(gear(1,a,-half),gear(2,b,half),.140625);
}
bool matches(const Gear &a,const Gear &b) {
    auto &m=a.mount,&n=b.mount;
    for(int i:{0,1}) {
        auto x=m.bearings[i],y=n.bearings[i];
        if(x.id!=y.id || x.width!=y.width || x.centre!=y.centre) return false;
    }
    return m.id==n.id && m.frame.origin==n.frame.origin && m.frame.x==n.frame.x && m.frame.y==n.frame.y &&
           m.frame.z==n.frame.z && m.length==n.length && m.radius==n.radius && m.density==n.density &&
           m.shaft==n.shaft && m.material==n.material && a.id==b.id && a.teeth==b.teeth && a.module==b.module &&
           a.centre==b.centre && a.width==b.width && a.material==b.material && a.density==b.density;
}
}
GearLab::GearLab(unsigned kit):gears(buildPair(kit)) {gears.set(0,{{double(torque)}, {}});}

const char *GearLab::key(int k) {
    auto u=gears.settings();
    if(k>='1' && k<='3') {
        if(auto p=read();p.a.omega || p.speedB) return "Stop both shafts before a new trial";
        *this=GearLab(k-'0');
        return "Fresh trial   /   P  Run";
    }
    switch(k) {
    case 'G': {
        bool engage=!gears.accepted().engaged;
        if(!gears.connect(time(),engage,true)) return "Out of phase   /   X  Stop both, then G";
        return engage?"Teeth aligned   /   Engaged":"B slid clear   /   Free shafts";
    }
    case ' ': u.a.drive=u.a.drive?0:torque; break;
    case 'A': case 'D': case 'R':
        torque=k=='R'?-torque:(torque<0?-1:1)*std::clamp(std::abs(torque)+(k=='A'?-1:1),1,12);
        if(u.a.drive) u.a.drive=torque;
        break;
    case 'J': case 'K': u.b.brake=std::clamp(u.b.brake+(k=='J'?-1:1),0.,20.); break;
    case 'U': u.a.load=std::fmod(u.a.load+1,13.); break;
    case 'L': u.b.load=std::fmod(u.b.load+1,13.); break;
    case 'B':
        if(u.a.dry) {u.a.dry=u.b.dry=0; u.a.viscous=u.b.viscous=.4;}
        else if(u.a.viscous) u.a.viscous=u.b.viscous=0;
        else u.a.dry=u.b.dry=.5;
        break;
    case 'X':
        if(u.a.brake) u.a.brake=u.b.brake=0;
        else {u.a.drive=0; u.a.brake=u.b.brake=20;}
        break;
    default:return nullptr;
    }
    gears.set(time(),u);
    return nullptr;
}

save::Bytes GearLab::checkpoint() const {
    records::Writer w;
    w.put(0x31424c47); // GLB1
    w.wide(ticks);
    w.put(unsigned(torque+12));
    auto data=gears.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}

GearLab GearLab::restore(records::View data) {
    records::valid(data.size()>4);
    records::Reader r{data.first(data.size()-4)};
    records::valid(records::Reader{data.last(4)}.get()==records::checksum(r.rest) && r.get()==0x31424c47);
    auto tick=r.wide();
    auto setting=r.get();
    records::valid(tick<(1ULL<<52) && setting<=24 && setting!=12);
    auto pair=GearPair::restore(r.rest);
    auto n=pair.driver().teeth;
    GearLab result(n==18?1:n==22?2:3);
    records::valid(matches(result.gears.driver(),pair.driver()) && matches(result.gears.driven(),pair.driven())
                   && result.gears.stroke()==pair.stroke());
    auto [a,b]=pair.settings();
    result.torque=int(setting)-12;
    records::valid((!a.drive || a.drive==result.torque) && (!a.brake || a.brake==20) &&
                   a.dry==b.dry && a.viscous==b.viscous && (!a.dry || (a.dry==.5 && !a.viscous)) &&
                   (!a.viscous || a.viscous==.4) && b.brake<=20 && a.load<=12 && b.load<=12);
    for(double x:{a.load,b.load,b.brake}) records::valid(std::floor(x)==x);
    result.ticks=tick;
    result.gears=std::move(pair);
    (void)result.read();
    return result;
}
} // namespace clearing
