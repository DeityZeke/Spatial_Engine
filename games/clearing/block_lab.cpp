#include "block_lab.hpp"

namespace clearing {
using namespace mechanics;
namespace {
constexpr double wood=600,stone=2600;
constexpr double bed=.2;
BlockRig setup(unsigned kit) {
    records::valid(kit>=1 && kit<=9);
    std::vector<Block> parts;
    Track t;
    Block left{{-.55,bed+.11,0},{.22,.22,.22},wood},right=left;
    right.centre.x=.55;right.density=stone;
    switch(kit) {
    case 1:
        left.centre.y=right.centre.y=1.07;
        break;
    case 2:
        left.force.x=20;
        break;
    case 3:
        left.centre.x=-.66;right.centre.x=-.15;
        left.force.x=130;
        t.grip=.3;t.slide=.2;
        break;
    case 4:
        left.centre.x=-.82;right.centre.x=0;
        left.velocity.x=1.5;
        t.grip=t.slide=0;
        break;
    case 5:
        left.centre={0,.77,0};right.centre={0,.99,0};
        break;
    default:
        // Identical broad faces. Wind is prescribed independently at both.
        t.airDensity=1.225;t.wind=14;
        left.size=right.size={.048,.36,.30};
        left.centre={-.7,kit==9?1.:bed+.18,0};
        right.centre={.38,left.centre.y,0};
        if(kit==7) {right.density=wood;right.fixed=true;}
        if(kit==8) {t.grip=.9;t.slide=.6;}
        break;
    }
    parts.push_back(left);
    if(kit!=2) parts.push_back(right);
    parts.push_back({{0,.12,0},{2.48,.16,.54},wood,{},{},true});
    for(int sign:{-1,1}) parts.push_back({{sign*1.22,.8,0},{.08,1.20,.44},stone,{},{},true});
    if(kit==5) parts.push_back({{0,.62,0},{1.04,.08,.48},wood,{},{},true});
    return BlockRig(parts,t);
}
}
BlockLab::BlockLab(unsigned trial):kit(trial),rig(setup(kit)) {}
const char *BlockLab::name() const {
    constexpr const char *names[]={"Twin drop","Grip","Push","Impact","Stack","Wind","Fixed","Rough","Airborne"};
    return names[kit-1];
}
const char *BlockLab::key(int k) {
    if(k>='1' && k<='9') {
        *this=BlockLab(k-'0');
        return "Ready   /   P  Run";
    }
    auto t=rig.track();
    auto b=rig.bodies()[selection];
    switch(k) {
    case '\t': selection=(selection+1)%samples();return nullptr;
    case 'F':
        if(!t.grip) {t.grip=.45;t.slide=.30;}
        else if(t.grip<.9) {t.grip=.9;t.slide=.6;}
        else t.grip=t.slide=0;
        rig.configure(t);return nullptr;
    case ' ': t.airDensity=t.airDensity?0:1.225;
        if(!t.wind) t.wind=14;
        rig.configure(t);return nullptr;
    case 'R': t.wind=t.wind?-t.wind:-14; t.airDensity=1.225;rig.configure(t);return nullptr;
    case 'G': {
        if(!shelf()) return "5   /   Drop shelf";
        auto support=rig.bodies().back();
        support.centre.z=support.centre.z?0:.85;
        try {rig.replace(unsigned(rig.bodies().size()-1),support);}
        catch(const std::invalid_argument &) {return "Shelf blocked";}
        return support.centre.z?"Shelf retracted":"Shelf extended";
    }
    case 'X': b.force.x=0;break;
    case 'A': case 'D': b.force.x=std::clamp(b.force.x+(k=='A'?-10:10),-250.,250.);break;
    case 'K': case 'M': case 'Y':
        if(b.velocity!=Vec{}) return "Stop the sample first";
        if(k=='K') b.fixed=!b.fixed;
        if(k=='M') b.density=b.density==wood?stone:wood;
        if(k=='Y') {
            double base=kit>=6?.048:.22;
            b.size.x=b.size.x==base?1.5*base:base;
        }
        break;
    default:return nullptr;
    }
    try {rig.replace(selection,b);}
    catch(const std::invalid_argument &) {return "Blocked   /   No change";}
    return nullptr;
}
save::Bytes BlockLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c4242); // BBL1
    w.put(kit);w.put(selection);
    auto body=rig.checkpoint();
    w.data.insert(w.data.end(),body.begin(),body.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
BlockLab BlockLab::restore(records::View data) {
    using records::valid;
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314c4242);
    BlockLab lab(r.get());
    lab.selection=r.get();
    auto loaded=BlockRig::restore(r.rest);
    auto &fresh=lab.rig;
    valid(lab.selection<lab.samples() && loaded.bodies().size()==fresh.bodies().size());
    auto t=loaded.track();
    valid(t.gravity==9.81 && (t.airDensity==0 || t.airDensity==1.225) &&
          (t.wind==0 || std::abs(t.wind)==14) &&
          ((t.grip==0 && t.slide==0) || (t.grip==.45 && t.slide==.3) ||
           (t.grip==.9 && t.slide==.6) || (t.grip==.3 && t.slide==.2)));
    for(unsigned i=0;i<loaded.bodies().size();++i) {
        auto a=fresh.bodies()[i],b=loaded.bodies()[i];
        if(i<lab.samples()) {
            valid((b.density==wood || b.density==stone) && b.centre.z==0 &&
                  (a.size.x==b.size.x || a.size.x*1.5==b.size.x) &&
                  a.size.y==b.size.y && a.size.z==b.size.z && b.force.y==0 &&
                  std::abs(b.force.x)<=250 && std::fmod(b.force.x,10.)==0);
        } else {
            if(lab.shelf() && i+1==loaded.bodies().size() && b.centre.z==.85) a.centre.z=.85;
            valid(a.centre==b.centre && a.size==b.size && b.fixed && a.density==b.density && b.force==Vec{});
        }
    }
    lab.rig=loaded;
    return lab;
}
} // namespace clearing
