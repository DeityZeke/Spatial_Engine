#include "activation.hpp"
#include <chrono>
#include <set>

namespace spatial::mechanics {
namespace {
using records::valid;
constexpr double g=9.81;
constexpr double maxDt=double(MaterialActivity::maxStep)/WorldCalendar::unitsPerSecond;
using Clock=std::chrono::steady_clock;
using ShapeKey=std::array<double,3>;
// The index only contains query evidence. Keep repeated extents shared
// across the owners qualified by one publication.
Domain witness(DomainId id,Box box,std::map<ShapeKey,std::shared_ptr<const Obstacles>> &pool) {
    auto size=box.hi-box.lo;
    auto &shape=pool[{size.x,size.y,size.z}];
    if(!shape) {
        // Local conversion may round at the far end. Pad outwards.
        Vec pad{1e-8,1e-8,1e-8};
        shape=std::make_shared<const Obstacles>(Scene{{{1,Box{pad*(-1),size+pad},0}},{}});
    }
    return {id,0,{box.lo},shape};
}
void validate(Box box) {
    valid(std::isfinite(length(box.lo)+length(box.hi)));
    for(int i=0;i<3;i++) valid(box.lo[i]<=box.hi[i]);
}
}

MaterialActivity::MaterialActivity(std::vector<MovingMaterial> owners,Policy p):policy(p) {
    valid(!owners.empty() && (p==Policy::eager || p==Policy::poll ||
          p==Policy::retained || p==Policy::selective));
    for(auto &owner:owners) {
        valid(owner.stock().pieces().empty());
        auto id=owner.stock().solid().body.field().domain;
        owner.forgetSupport();
        valid(sites.emplace(id,Site{std::move(owner),0,{}}).second);
    }
    for(auto &[id,s]:sites) active.push_back(id);
}
MaterialActivity::Time MaterialActivity::time(DomainId id) const {
    const auto &site=sites.at(id);
    return {age.physical(),site.evaluated,site.footprint.has_value()};
}
size_t MaterialActivity::storageBytes() const {
    size_t bytes=sizeof(*this)+active.capacity()*sizeof(DomainId);
    std::set<const Obstacles*> counted;
    if(footprints) bytes+=sizeof(Domains)+footprints->obstacles().storageBytes();
    for(auto &[id,s]:sites) {
        bytes+=sizeof(decltype(sites)::value_type)+s.body.storageBytes()-sizeof(MovingMaterial);
        if(footprints && s.footprint) {
            auto p=footprints->get(id).geometry.get();
            if(counted.insert(p).second) bytes+=sizeof(*p)+p->storageBytes();
        }
    }
    return bytes;
}

MaterialActivity::Step MaterialActivity::advance(Units units,std::shared_ptr<const Domains> fixed,
        const Journal &history,std::span<const AppliedLoad> loads,std::span<const Box> arrivals,
        Timing *timing) {
    auto stamp=timing?Clock::now():Clock::time_point{};
    auto segment=[&] {
        auto start=stamp;
        stamp=Clock::now();
        return std::chrono::duration<double,std::micro>(stamp-start).count();
    };
    if(timing) *timing={};
    valid(units>0 && units<=maxStep);
    if(age.paused()) return {};
    auto clock=age;
    clock.advance(units);
    double dt=double(units)/WorldCalendar::unitsPerSecond;
    valid(fixed && history.revision()==fixed->revision() && (!fixedAtStep ||
          fixedAtStep==fixed || fixedAtStep->revision()<fixed->revision()));
    Step q;
    auto records=history.records();
    auto revision=fixedAtStep?fixedAtStep->revision():0;
    q.missingHistory=revision && revision!=history.revision() &&
                     (records.empty() || records.front().from>revision);
    bool all=policy==Policy::poll || policy==Policy::eager || !fixedAtStep || q.missingHistory;
    std::vector<DomainId> work;
    DomainId previous=0;
    for(auto &load:loads) {
        valid(load.id>=previous && sites.contains(load.id));
        previous=load.id;
    }
    for(auto box:arrivals) validate(box);
    if(all) {
        work.reserve(sites.size());
        for(auto &[id,s]:sites) work.push_back(id);
    } else if(policy==Policy::retained) {
        // Same retained reaction as selective, with an explicit per-owner
        // scan instead of the spatial reverse lookup. Useful at small N.
        auto first=loads.begin();
        for(auto &[id,s]:sites) {
            bool affected=!s.footprint || (first!=loads.end() && first->id==id);
            while(first!=loads.end() && first->id==id) ++first;
            if(!affected) {
                ++q.queries;
                affected=revision!=history.revision() && history.affects(revision,0,
                   {Channel::geometry,Channel::pose,Channel::availability,
                    Channel::temperature,Channel::representation,Channel::permeability,Channel::derived},s.footprint);
                for(auto box:arrivals) if(overlaps(*s.footprint,box)) affected=true;
            }
            if(affected) work.push_back(id);
        }
    } else {
        work=active;
        auto discover=[&](Box box) {
            ++q.queries;
            if(!footprints) return;
            auto hits=footprints->candidates(box,sites.size());
            valid(hits.has_value());
            q.visits+=hits->size();
            for(auto &hit:*hits) work.push_back(hit.domain);
        };
        if(revision!=history.revision()) for(auto &r:records) if(r.to>revision)
            for(auto &change:r.changes) {
                // Any published support metadata may affect the provider.
                // Only an explicitly appearance-only change is irrelevant.
                if(change.channel==Channel::appearance) continue;
                if(change.before) discover(change.before->world);
                if(change.after) discover(change.after->world);
            }
        for(auto box:arrivals) discover(box);
        for(auto &load:loads) work.push_back(load.id);
        if(work.size()!=active.size()) {
            std::sort(work.begin(),work.end());
            work.erase(std::unique(work.begin(),work.end()),work.end());
        }
    }
    q.evaluated=work.size();
    if(timing) timing->discoveryUs=segment();

    // Leave every old participant intact until even the last solve and
    // placement update have succeeded. Static cases do not copy material.
    struct Update {Site *to;std::optional<Box> rest;};
    struct Motion {Site *to;MovingMaterial next;};
    std::vector<Update> updates;
    std::vector<Motion> changes;
    std::vector<Domain> install;
    std::vector<DomainId> retire,nextActive;
    std::map<ShapeKey,std::shared_ptr<const Obstacles>> shapes;
    double held=all?0:restingKg;
    updates.reserve(work.size());
    // Capacity for previously moving owners, without a full-size proposal
    // allocation when the population is first certified at rest.
    size_t expected=policy==Policy::eager?work.size():(fixedAtStep?active.size():0);
    changes.reserve(expected);
    nextActive.reserve(expected);
    for(auto id:work) {
        auto &site=sites.at(id);
        const auto &owner=site.body;
        double kg=owner.mass(id).kg;
        size_t n=0;
        while(n<loads.size() && loads[n].id==id) ++n;
        std::optional<Box> rest;
        MaterialStep result;
        if(!n && policy!=Policy::eager)
            rest=owner.supportedFootprint(*fixed,maxDt,g,result);
        if(rest) {
            ++q.qualified;
            if(all || !site.footprint) held+=kg;
            if(policy==Policy::selective && rest!=site.footprint)
                install.push_back(witness(id,*rest,shapes));
        } else {
            if(site.footprint) {
                if(!all) held-=kg;
                if(policy==Policy::selective) retire.push_back(id);
            }
            auto &proposal=changes.emplace_back(Motion{&site,owner}).next;
            q.candidates+=result.candidates;
            result=proposal.step(owner.revision(),dt,{0,-g,0},fixed,history,loads.first(n));
            // Avoid pinning one departed terrain generation per site.
            proposal.forgetSupport();
            q.solved+=result.solved;
            q.impacts+=result.impacts;
            q.normalImpulse+=result.normalImpulse;
            q.lossJ+=result.lossJ;
            nextActive.push_back(id);
        }
        updates.push_back({&site,rest});
        q.candidates+=result.candidates;
        loads=loads.subspan(n);
    }
    q.sleeping=sites.size()-nextActive.size();
    if(!q.sleeping) held=0;
    q.normalImpulse+=held*g*dt;
    valid(loads.empty() && std::isfinite(q.normalImpulse+q.lossJ+held));
    if(timing) timing->solveUs=segment();

    auto nextIndex=footprints;
    if(!install.empty() || !retire.empty()) {
        nextIndex=footprints?footprints->updated(footprints->revision(),install,retire):
                             Domains::paged(1,install);
    }
    static_assert(std::is_nothrow_move_assignable_v<MovingMaterial>);
    for(auto &change:changes) change.to->body=std::move(change.next);
    for(auto &u:updates) {
        u.to->evaluated=clock.physical();
        u.to->footprint=u.rest;
    }
    age=clock;
    active=std::move(nextActive);
    fixedAtStep=std::move(fixed);
    footprints=std::move(nextIndex);
    restingKg=held;
    if(timing) timing->publicationUs=segment();
    return q;
}

save::Bytes MaterialActivity::checkpoint() const {
    records::Writer w;
    w.put(0x31544341); // ACT1
    auto t=age.checkpoint();
    w.data.insert(w.data.end(),t.begin(),t.end());
    w.wide(sites.size());
    for(auto &[id,s]:sites) {
        auto data=s.body.checkpoint();
        w.wide(id);
        w.wide(s.evaluated);
        w.put(records::U32(data.size()));
        w.data.insert(w.data.end(),data.begin(),data.end());
        valid(w.data.size()+4<=save::limit(save::Budget::largeField));
    }
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
MaterialActivity MaterialActivity::restore(records::View data,Policy p) {
    valid(data.size()>=4 && data.size()<=save::limit(save::Budget::largeField));
    records::Reader r{data.first(data.size()-4)};
    valid(records::checksum(r.rest)==records::Reader{data.last(4)}.get() && r.get()==0x31544341);
    auto clock=WorldCalendar::restore(r.take(32));
    auto count=r.wide();
    valid(count<=r.rest.size()/20);
    std::vector<MovingMaterial> bodies;
    std::vector<Units> evaluated;
    DomainId previous=0;
    for(Units i=0;i<count;++i) {
        auto id=r.wide(),time=r.wide();
        valid(id>previous && time<=clock.physical());
        previous=id;
        evaluated.push_back(time);
        bodies.push_back(MovingMaterial::restore(r.take(r.get())));
        valid(id==bodies.back().stock().solid().body.field().domain);
    }
    valid(r.rest.empty());
    MaterialActivity result(std::move(bodies),p);
    result.age=clock;
    size_t i=0;
    for(auto &[id,s]:result.sites) s.evaluated=evaluated[i++];
    return result;
}
} // namespace spatial::mechanics
