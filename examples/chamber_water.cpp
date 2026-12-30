#include "chamber_water.hpp"

namespace formations {
using namespace spatial;
namespace {
// The layer around the two reservoirs must have no other available
// volume. The top of the receiver is an explicit finite model boundary.
bool certified(const BasinSite &s,double wallVoid) {
    auto room=s.space(Chamber::room),shaft=s.space(ChamberWater::receiver);
    if(!room.known() || !shaft.known() || !room.solids.empty() || !shaft.solids.empty())return false;
    auto collar=s.space(ChamberWater::guard).capacity();
    return collar && std::abs(*collar-volume(room.region)-volume(shaft.region)-wallVoid)<1.e-10;
}
SpaceRegion fullAir(Box b,SpaceStamp stamp) {
    return {b,stamp,SpaceStatus::known,{ConvexSpace::box(b)},{}};
}
}

bool ChamberWater::bind(const BasinSite &s,bool wallOnly) {
    if(!s.wedges())return false;
    Box left=Chamber::wall,right=left;
    left.lo.x=right.hi.x=divider;
    auto a=s.space(left),b=s.space(right);
    if(!a.known() || !b.known() || a.stamp!=b.stamp)return false;
    if(!wallOnly && !certified(s,*a.capacity()+*b.capacity()))return false;
    auto stamp=a.stamp;
    // Retain proof that the larger supports are entirely free. A pinned
    // stroke affects neither interior, so no chart walk is needed there.
    std::array regions{fullAir(Chamber::room,stamp),std::move(a),std::move(b),fullAir(receiver,stamp)};
    std::span<const SpaceRegion> view(regions);
    auto room=CapacityCurve::make(view.first(2)),shaft=CapacityCurve::make(view.last(2));
    if(!room || !shaft)return false;
    SpaceGraph interface(view.subspan(1,2));
    if(!interface.known())return false;
    std::vector<SpaceFace> openings;
    for(auto &link:interface.links)
        if(interface.nodes[link.a].region!=interface.nodes[link.b].region)
            openings.push_back(std::move(link.opening));
    auto next=SpaceFlow::make(openings);
    if(!next)return false;
    curves={std::move(*room),std::move(*shaft)};
    port=std::move(*next);
    edits=stamp.edits;
    chart=stamp.geometry;
    publication=s.publicationId();
    resting=false;
    return true;
}

std::optional<ChamberWater> ChamberWater::create(const BasinSite &s) {
    ChamberWater water;
    if(!water.bind(s,false))return {};
    return water;
}
bool ChamberWater::current(const BasinSite &s) const {
    return publication==s.publicationId() && edits==s.generation() && chart==s.regions[0].revision();
}
bool ChamberWater::requalify(const BasinSite &s) {
    auto next=create(s);
    if(!next)return false;
    for(unsigned i=0;i<2;++i)
        if(next->limitKg(i)!=limitKg(i) || inventory.pools[i].kg>next->limitKg(i))return false;
    next->inventory=inventory;
    *this=std::move(*next);
    return true;
}

bool ChamberWater::edit(BasinSite &site,Box box,bool wedge,bool undo) {
    if(!current(site))return false;
    if(undo && (site.scars().empty() || site.scars().back()!=box))return false;
    if(!undo && site.scars().size()>=Outcrop::playLimit)return false;
    auto apply=[&](BasinSite &s) {
        return undo?s.mend(edits):s.carve(edits,box,Outcrop::boxLimit,wedge);
    };
    if(!volume(intersection(box,guard))) {
        if(!apply(site))return false;
        edits=site.generation();
        publication=site.publicationId();
        return true;
    }
    if(!pinned(box))return false;
    auto staged=site;
    if(!apply(staged))return false;
    ChamberWater next;
    next.inventory=inventory;
    if(!next.bind(staged,true))return false;
    next.inventory.displaced=0;
    for(unsigned i=0;i<2;++i) {
        // Undo is a monotone contraction. Subtract capacity at the OLD
        // stage to intersect just the returning solid with actual water.
        double kg=inventory.pools[i].kg;
        if(kg>next.limitKg(i))return false;
        if(undo)next.inventory.displaced+=std::max(0.,kg-density*next.curves[i].capacity(level(i)));
    }
    site=std::move(staged);
    *this=std::move(next);
    return true;
}

bool ChamberWater::pump(unsigned side,double kg) {
    if(side>=2 || !std::isfinite(kg))return false;
    auto &pool=inventory.pools[side],&reserve=inventory.reserve;
    if(kg>0) {
        double add=std::min({reserve.kg,kg,limitKg(side)-pool.kg});
        if(pool.kg+add>limitKg(side))add=std::nextafter(add,0.);
        if(add<=0)return false;
        pool.add(reserve.take(add));
    } else {
        if(!pool.kg || !kg)return false;
        reserve.add(pool.take(std::min(-kg,pool.kg)));
    }
    resting=false;
    return true;
}
void ChamberWater::advance() {
    if(inventory.ticks==UINT64_MAX)return;
    ++inventory.ticks;
    if(resting)return;
    auto &p=inventory.pools;
    double kg=density*port.advance(curves[0],curves[1],p[0],p[1],1./60);
    if(kg>0)inventory.forward+=kg;
    else if(kg<0)inventory.reverse-=kg;
    else resting=true;
}
size_t ChamberWater::storageBytes() const {
    size_t bytes=sizeof(*this)+port.storageBytes()-sizeof(port);
    for(auto &c:curves)bytes+=c.storageBytes()-sizeof(c);
    return bytes;
}
save::Bytes ChamberWater::checkpoint() const {
    records::Writer w;
    w.put(1);
    w.wide(edits);w.wide(chart);w.wide(inventory.ticks);
    for(auto v:{inventory.pools[0],inventory.pools[1],inventory.reserve}) {
        w.real(v.kg);w.real(v.joules);
    }
    w.real(inventory.forward);w.real(inventory.reverse);w.real(inventory.displaced);
    records::seal(w);
    return std::move(w.data);
}
ChamberWater ChamberWater::restore(const BasinSite &site,records::View bytes) {
    auto r=records::openChecked(bytes);
    auto trial=create(site);
    records::valid(trial && r.get()==1 && r.wide()==trial->edits && r.wide()==trial->chart);
    auto &s=trial->inventory;
    s.ticks=r.wide();
    Liquid total;
    for(auto p:{&s.pools[0],&s.pools[1],&s.reserve}) {
        *p={r.real(),r.real()};
        p->validate();
        total.add(*p);
    }
    s.forward=r.real();s.reverse=r.real();s.displaced=r.real();
    records::valid(r.rest.empty() && s.forward>=0 && s.reverse>=0 && s.displaced>=0 &&
                   s.displaced<=supplyKg && s.ticks<UINT64_MAX &&
                   s.pools[0].kg<=trial->limitKg(0) && s.pools[1].kg<=trial->limitKg(1) &&
                   std::abs(total.kg-supplyKg)<1.e-7 && std::abs(total.joules-energy)<.01);
    return std::move(*trial);
}
} // namespace formations
