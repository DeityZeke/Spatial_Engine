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
GearLab::GearLab(unsigned kit,bool physical):gears(buildPair(kit)) {
    gears.set(0,{{double(torque)}, {}});
    if(physical) contact.emplace(gears);
}
void GearLab::advance() {
    if(contact) contact->advance(gears.settings(),1./60);
    ++ticks;
}

const char *GearLab::key(int k) {
    auto u=gears.settings();
    bool adaptive=contact && contact->adaptiveEnabled();
    if(contact && k=='I') {
        contact->setAdaptive(!adaptive);
        return adaptive?"Full tooth contact":"Adaptive   /   Acquiring contact";
    }
    if(contact && (k=='M' || k=='C')) {
        if(auto p=read();p.a.omega || p.speedB) return "X  Stop both before a new trial";
        auto cfg=contact->config();
        unsigned bit=1u<<(gears.driver().teeth-1);
        if(k=='M') cfg.missingA=!cfg.missingA?bit:cfg.missingA==bit?bit|(bit>>1):0;
        else cfg.clearance=cfg.clearance==0?.003:cfg.clearance==.003?.05:0;
        contact.emplace(gears,cfg);
        contact->setAdaptive(adaptive);
        ticks=0;
        return "New geometry   /   P  Run";
    }
    if(k>='1' && k<='3') {
        if(auto p=read();p.a.omega || p.speedB) return "Stop both shafts before a new trial";
        *this=GearLab(k-'0',contact.has_value());
        if(contact) contact->setAdaptive(adaptive);
        return "Fresh trial   /   P  Run";
    }
    switch(k) {
    case 'G': {
        if(contact) {
            bool seat=!read().engaged;
            if(!contact->insert(seat)) return "Teeth obstruct slide   /   X  Stop both, then G";
            return seat?"Inserted   /   Waiting for contact":"B slid clear   /   Free shafts";
        }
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
    gears.set(contact?0:time(),u);
    return nullptr;
}

save::Bytes GearLab::checkpoint() const {
    records::Writer w;
    w.put(contact?0x32424c47:0x31424c47); // GLB2 adds a contact continuation
    w.wide(ticks);
    w.put(unsigned(torque+12));
    auto data=gears.checkpoint();
    if(contact) w.put(unsigned(data.size()));
    w.data.insert(w.data.end(),data.begin(),data.end());
    if(contact) {
        auto c=contact->checkpoint();
        w.data.insert(w.data.end(),c.begin(),c.end());
    }
    w.put(records::checksum(w.data));
    return std::move(w.data);
}

GearLab GearLab::restore(records::View data) {
    records::valid(data.size()>4);
    records::Reader r{data.first(data.size()-4)};
    records::valid(records::Reader{data.last(4)}.get()==records::checksum(r.rest));
    auto tag=r.get();
    records::valid(tag==0x31424c47 || tag==0x32424c47);
    bool physical=tag==0x32424c47;
    auto tick=r.wide();
    auto setting=r.get();
    records::valid(tick<(1ULL<<52) && setting<=24 && setting!=12);
    auto pair=GearPair::restore(physical?r.take(r.get()):r.rest);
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
    if(physical) {
        result.contact=ToothContact::restore(result.gears,r.rest);
        auto cfg=result.contact->config();
        unsigned bit=1u<<(n-1);
        records::valid(cfg.detail==1 && cfg.substeps==1 && (!cfg.missingA || cfg.missingA==bit || cfg.missingA==(bit|(bit>>1))) &&
                       (cfg.clearance==0 || cfg.clearance==.003 || cfg.clearance==.05) &&
                       result.gears.accepted().a.time==0 &&
                       std::abs(result.read().a.time-result.time())<1e-8*(1+result.time()));
    }
    (void)result.read();
    return result;
}
} // namespace clearing
