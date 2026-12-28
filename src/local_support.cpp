#include "local_support.hpp"
#include "contact_islands.hpp"
#include <set>

namespace spatial::mechanics {
namespace {
using records::valid;
constexpr Vec unit[]{ {1,0,0},{0,1,0},{0,0,1} };
Box sweep(Vec a,Vec b,double radius) {
    Vec pad=Vec{1,1,1}*radius;
    return {Vec{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)}-pad,
            Vec{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)}+pad};
}
// A sphere touching a rectangular slab along a single axis has a plane
// witness while its centre projects onto that face. Certify the whole
// possible drift on the transverse axes. Reject unresolved edge contacts.
std::vector<BallPlane> witnesses(const Domains &fixed,const Body3 &b,size_t &visits) {
    Vec p=b.pose.origin;
    double r=b.size.x;
    auto items=fixed.candidates(sweep(p,p,1.5*r+1e-9),256);
    valid(items.has_value());
    visits+=items->size();
    std::sort(items->begin(),items->end(),[](auto &l,auto &r){
        return std::pair{l.domain,l.local.id}<std::pair{r.domain,r.local.id};
    });
    std::vector<BallPlane> faces;
    for(auto &[id,item]:*items) {
        auto &pose=fixed.world(id);
        valid(id!=b.id && pose.x==unit[0] && pose.y==unit[1] && pose.z==unit[2] &&
              !std::holds_alternative<Triangle>(item.shape));
        auto a=item.bounds();
        a={pose.point(a.lo),pose.point(a.hi)};
        double nearest=0;
        int axis=-1;
        for(int k=0;k<3;++k) {
            valid(a.hi[k]>a.lo[k]);
            double d=std::max({0.,a.lo[k]-p[k],p[k]-a.hi[k]});
            nearest+=d*d;
            if(d>0) axis=k;
        }
        if(std::sqrt(nearest)>1.5*r+1e-10) continue;
        valid(axis!=-1);
        for(int k=0;k<3;++k) if(k!=axis)
            valid(p[k]-.5*r>=a.lo[k] && p[k]+.5*r<=a.hi[k]);
        auto face=p[axis]>=a.hi[axis]?BallPlane{unit[axis],a.hi[axis]}:
                                      BallPlane{unit[axis]*-1,-a.lo[axis]};
        if(std::find(faces.begin(),faces.end(),face)==faces.end()) faces.push_back(face);
    }
    return faces;
}
}
LocalSupport::LocalSupport(std::vector<Body3> input) {
    valid(!input.empty());
    time=input.front().time;
    std::map<double,std::shared_ptr<const Obstacles>> shapes;
    std::vector<Domain> parts;
    for(const auto &b:input) {
        b.validate();
        valid(b.time==time && b.shape==Solid::ball);
        auto &shape=shapes[b.size.x];
        if(!shape) shape=std::make_shared<const Obstacles>(Scene{{{1,sweep({},{},b.size.x),0}},{}});
        parts.push_back({b.id,0,b.pose,shape});
        valid(sites.emplace(b.id,Site{sites.size(),b.material,b.size.x,b.density,b.velocity,b.spinMomentum,{}}).second);
    }
    placements=Domains::paged(1,parts);
}
Body3 LocalSupport::sample(DomainId id) const {
    auto &s=sites.at(id);
    return {id,s.material,Solid::ball,{s.radius,0,0},s.density,placements->world(id),s.velocity,s.spin,time};
}
std::vector<Body3> LocalSupport::bodies() const {
    std::vector<const decltype(sites)::value_type *> order;
    order.reserve(sites.size());
    for(auto &s:sites) order.push_back(&s);
    std::sort(order.begin(),order.end(),[](auto a,auto b){return a->second.order<b->second.order;});
    std::vector<Body3> result;
    result.reserve(order.size());
    for(auto s:order) result.push_back(sample(s->first));
    return result;
}
size_t LocalSupport::bytes() const {
    size_t total=sizeof(*this)+sites.size()*sizeof(decltype(sites)::value_type)+
        moving.capacity()*sizeof(DomainId)+sizeof(Domains)+placements->obstacles().storageBytes();
    std::set<const Obstacles *> seen;
    for(auto &[id,s]:sites) {
        total+=s.loads.capacity()*sizeof(DomainId);
        auto p=placements->get(id).geometry.get();
        if(seen.insert(p).second) total+=sizeof(Obstacles)+p->storageBytes();
    }
    return total;
}
LocalStep LocalSupport::step(double dt,Vec gravity,std::shared_ptr<const Domains> fixed,
                             const Journal &journal,std::span<const DomainId> remove) {
    valid(dt>=1e-9 && dt<=1 && time+dt>time && std::isfinite(length(gravity)+time+dt) && fixed &&
          journal.revision()>=cursor);
    if(supports && supports!=fixed) {
        valid(fixed->revision()>supports->revision() && journal.revision()>cursor);
    }
    LocalStep q;
    std::set<DomainId> gone,work;
    std::vector<DomainId> queue;
    auto wake=[&](DomainId id) {
        if(!gone.contains(id) && work.insert(id).second) queue.push_back(id);
    };
    for(auto id:remove) valid(sites.contains(id) && gone.insert(id).second);
    for(auto id:gone) for(auto other:sites.at(id).loads) wake(other);
    auto query=[&](Box region,auto visit) {
        auto hits=placements->candidates(region,sites.size());
        valid(hits.has_value());
        q.visits+=hits->size();
        for(auto &hit:*hits) visit(hit.domain);
    };
    auto history=journal.records();
    bool stale=cursor!=journal.revision() && (history.empty() || history.front().from>cursor);
    if(!supports || stale || interval!=dt || acceleration!=gravity) {
        for(auto &[id,s]:sites) wake(id);
    } else {
        for(auto id:moving) wake(id);
        if(cursor!=journal.revision()) for(auto &record:history) if(record.to>cursor)
            for(auto &change:record.changes) {
                if(change.channel!=Channel::geometry && change.channel!=Channel::pose &&
                   change.channel!=Channel::availability && change.channel!=Channel::representation) continue;
                // Boundary edits are instantaneous. Test both departure
                // and arrival without waking the space in between.
                if(change.before) query(change.before->world,wake);
                if(change.after) query(change.after->world,wake);
            }
    }
    q.seeds=queue.size();
    std::vector<Body3> trial;
    std::vector<contacts::Row> rows;
    SupportStep solve;
    // Close over actual transmitted loads. Then certify the trial against
    // dormant neighbours. Discard and repeat at the original accepted
    // time if any previously unloaded contact would start carrying load.
    for(size_t first=0;first<queue.size();) {
        for(;first<queue.size();++first)
            for(auto other:sites.at(queue[first]).loads) wake(other);
        ++q.passes;
        trial.clear();
        std::vector<std::vector<BallPlane>> faces;
        for(auto id:work) {
            trial.push_back(sample(id));
            faces.push_back(witnesses(*fixed,trial.back(),q.visits));
        }
        solve=contacts::settleLocal(trial,dt,gravity,faces,rows);
        q.iterations+=solve.iterations;
        q.candidates+=solve.candidates;
        if(work.size()+gone.size()==sites.size()) break;
        for(auto &b:trial) if(b.velocity!=Vec{}) {
            Vec p=placements->world(b.id).origin;
            query(sweep(p,b.pose.origin,b.size.x+1e-9),[&](DomainId id) {
                if(work.contains(id) || gone.contains(id)) return;
                ++q.candidates;
                Vec d=p-placements->world(id).origin;
                auto r=b.size.x+sites.at(id).radius;
                double approach=dot(d,b.velocity);
                if(approach>=0) return;
                double near=std::min(dt,-approach/dot(b.velocity,b.velocity));
                if(length(d)<=r+1e-10 || length(d+b.velocity*near)<r-1e-11) wake(id);
            });
        }
    }
    q.active=trial.size();
    q.islands=solve.islands;
    q.largest=solve.largestIsland;
    q.lossJ=solve.lossJ;
    q.integrationJ=solve.integrationJ;

    // Stage only changed motion and receipts. No accepted data are
    // modified until geometry, neighbour checks and allocations succeed.
    std::vector<Domain> edits;
    std::vector<Site> next;
    std::vector<DomainId> dynamic;
    next.reserve(trial.size());
    q.edges=links;
    q.contacts=loaded;
    q.wallImpulse=reaction;
    auto forget=[&](const Site &s) {
        q.contacts-=s.contacts;
        q.wallImpulse=q.wallImpulse-s.reaction;
    };
    for(auto id:gone) forget(sites.at(id));
    for(auto &b:trial) {
        auto &s=sites.at(b.id);
        forget(s);
        next.push_back({s.order,s.material,s.radius,s.density,b.velocity,b.spinMomentum,{}});
        // The last stopping impulse is not the next static reaction.
        if(s.velocity!=Vec{} || b.velocity!=Vec{} || b.spinMomentum!=Vec{}) dynamic.push_back(b.id);
        if(b.pose.origin!=placements->world(b.id).origin || b.spinMomentum!=Vec{}) {
            ++q.moved;
            edits.push_back({b.id,0,b.pose,placements->get(b.id).geometry});
        }
    }
    for(auto &row:rows) if(row.impulse>0) {
        auto &s=next[row.a];
        ++s.contacts;
        if(row.b==contacts::wall) s.reaction=s.reaction+row.normal*row.impulse;
        else {
            s.loads.push_back(trial[row.b].id);
            next[row.b].loads.push_back(trial[row.a].id);
        }
    }
    for(auto &s:next) {
        q.wallImpulse=q.wallImpulse+s.reaction;
        q.contacts+=s.contacts;
    }
    // Both endpoints of every replaced dependency are in work or gone.
    size_t before=0,after=0;
    for(auto id:gone) before+=sites.at(id).loads.size();
    for(auto id:work) before+=sites.at(id).loads.size();
    for(auto &s:next) after+=s.loads.size();
    valid(before%2==0 && after%2==0 && q.edges>=before/2);
    q.edges=q.edges-before/2+after/2;
    q.dormant=sites.size()-gone.size()-dynamic.size();
    auto published=placements;
    if(!edits.empty() || !gone.empty()) {
        DomainWork cost;
        published=placements->updated(placements->revision(),edits,remove,&cost);
        q.refitted=cost.rebuilt;
        q.reused=cost.reused;
    }
    for(size_t i=0;i<trial.size();++i) sites.at(trial[i].id)=std::move(next[i]);
    for(auto id:gone) sites.erase(id);
    moving=std::move(dynamic);
    placements=std::move(published);
    supports=std::move(fixed);
    cursor=journal.revision();
    loaded=q.contacts;
    reaction=q.wallImpulse;
    links=q.edges;
    acceleration=gravity;
    interval=dt;
    time+=dt;
    return q;
}
} // namespace spatial::mechanics
