#include "local_support.hpp"
#include "contact_islands.hpp"
#include <set>

namespace spatial::mechanics {
namespace {
using records::valid;

Box sweep(Vec a,Vec b,double radius) {
    Vec pad=Vec{1,1,1}*radius;
    return {Vec{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)}-pad,
            Vec{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)}+pad};
}
// Separation from the occupied closed solid in its own frame. A placement's
// world bounds can be much larger than the inclined or yawed box inside.
Vec separation(Vec p,Box box) {
    return {p.x-std::clamp(p.x,box.lo.x,box.hi.x),
            p.y-std::clamp(p.y,box.lo.y,box.hi.y),
            p.z-std::clamp(p.z,box.lo.z,box.hi.z)};
}
struct Entry {double t;Vec offset;};
// Moving point versus a box rounded by the sphere radius. Between
// crossings of the six slab boundaries the closest feature is fixed.
// Minimize the squared distance on each such interval, then take the
// first entering root. Grazing without penetration needs no impulse.
std::optional<Entry> firstEntry(Vec p,Vec drift,Box box,double r) {
    std::array<double,8> cuts{0,1};
    size_t n=2;
    for(int k=0;k<3;++k) if(drift[k]!=0)
        for(double side:{box.lo[k],box.hi[k]}) {
            double t=(side-p[k])/drift[k];
            if(t>0 && t<1) cuts[n++]=t;
        }
    std::sort(cuts.begin(),cuts.begin()+n);
    for(size_t j=1;j<n;++j) {
        double lo=cuts[j-1],hi=cuts[j];
        if(hi==lo) continue;
        auto mid=separation(p+drift*(.5*(lo+hi)),box);
        Vec v{mid.x?drift.x:0,mid.y?drift.y:0,mid.z?drift.z:0};
        auto start=separation(p+drift*lo,box);
        double a=dot(v,v),closing=-dot(v,start);
        if(closing<=0) continue;
        double near=std::min(hi-lo,closing/a);
        if(length(start+v*near)>=r-1e-11) continue;
        double c=std::max(0.,dot(start,start)-r*r);
        double t=lo+c/(closing+std::sqrt(std::max(0.,closing*closing-a*c)));
        valid(t>=lo && t<=hi+1e-10);
        return Entry{t,separation(p+drift*t,box)};
    }
    return {};
}

// Scratch for the current snapshot only. An exposed rim must be tested
// against the corrected trial, including deflections from other contacts.
struct Rim {
    size_t body;
    DomainId id;
    const Rigid *frame;
    Box box;
    Vec centre;
    BallPlane plane{};
    unsigned axes{};
    BallPlane tangent(Vec offset,Vec centreAtHit) {
        // The witness on the box maximizes dot(normal,point).
        double size=length(offset);
        valid(size>0);
        // At a rotated seam two faces can describe the same normal up
        // to roundoff on the transverse axes. Merge these constraints.
        auto clean=[&](double x){return std::abs(x)<=size*1e-12?0.:x/size;};
        Vec n{clean(offset.x),clean(offset.y),clean(offset.z)};
        axes=(n.x!=0)+(n.y!=0)+(n.z!=0);
        plane={frame->normal(n),dot(centreAtHit-centre-offset,n)};
        return plane;
    }
};
void add(std::vector<BallPlane> &planes,BallPlane plane) {
    // Shared coplanar seams need only one constraint per support direction.
    for(auto &q:planes) if(q.inward==plane.inward) {
        q.offset=std::max(q.offset,plane.offset);
        return;
    }
    planes.push_back(plane);
}
std::vector<BallPlane> witnesses(const Domains &fixed,const Body3 &b,size_t i,
                                 std::vector<Rim> &rims,size_t &visits) {
    Vec p=b.pose.origin;
    double r=b.size.x;
    auto items=fixed.candidates(sweep(p,p,1.5*r+1e-9),256);
    valid(items.has_value());
    visits+=items->size();
    std::sort(items->begin(),items->end(),[](auto &l,auto &r){
        return std::pair{l.domain,l.local.id}<std::pair{r.domain,r.local.id};
    });
    std::vector<BallPlane> planes;
    for(auto &[id,item]:*items) {
        valid(id!=b.id && !std::holds_alternative<Triangle>(item.shape));
        const auto &pose=fixed.world(id);
        Box box=item.bounds();
        for(int k=0;k<3;++k) valid(box.hi[k]>box.lo[k]);
        Vec local=pose.localPoint(p);
        auto offset=separation(local,box);
        double d=length(offset);
        valid(d>0 && d>=r-1e-9);
        if(d>1.5*r+1e-10) continue;
        unsigned covered=0;
        for(int k=0;k<3;++k)
            if(local[k]-.5*r>=box.lo[k] && local[k]+.5*r<=box.hi[k]) ++covered;
        auto &rim=rims.emplace_back(Rim{i,id,&pose,box,local});
        // The original plane control is exact over the entire possible
        // drift when the two transverse axes stay inside the face.
        if(covered==2 || d<=r+1e-12) add(planes,rim.tangent(offset,local));
    }
    return planes;
}

// Append at most the first blocking feature per sphere on this pass.
// Retest the rest only after the island has responded to that contact.
bool constrainRims(std::span<const Body3> trial,double dt,std::vector<Rim> &rims,
                   std::vector<std::vector<BallPlane>> &planes) {
    bool changed=false;
    for(size_t k=0;k<rims.size();) {
        size_t i=rims[k].body;
        const auto &b=trial[i];
        auto drift=b.velocity*dt;
        Rim *first=nullptr;
        Entry hit{};
        do {
            auto &rim=rims[k++];
            if(rim.axes) {
                // Both ends must remain in the witness half-space, even
                // after rounding the accepted position in world axes.
                auto actual=rim.frame->localPoint(b.pose.origin)-rim.centre;
                auto n=rim.frame->localDirection(rim.plane.inward);
                valid(dot(actual,n)-rim.plane.offset>=b.size.x-1e-9);
                continue;
            }
            if(drift==Vec{}) continue;
            auto u=rim.frame->localDirection(drift);
            if(auto e=firstEntry(rim.centre,u,rim.box,b.size.x);e && (!first || e->t<hit.t)) {
                first=&rim;
                hit=*e;
            }
        } while(k<rims.size() && rims[k].body==i);
        if(first) {
            auto point=first->centre+first->frame->localDirection(drift)*hit.t;
            add(planes[i],first->tangent(hit.offset,point));
            changed=true;
        }
    }
    return changed;
}
}
LocalSupport::LocalSupport(std::vector<Body3> input,ContactLaw c):law(c) {
    valid(!input.empty() && c.bounce==0 && c.slide>=0 && c.grip>=c.slide && c.grip<=10);
    time=input.front().time;
    std::map<double,std::shared_ptr<const Obstacles>> shapes;
    std::vector<Domain> parts;
    for(const auto &b:input) {
        b.validate();
        valid(b.time==time && b.shape==Solid::ball);
        auto &shape=shapes[b.size.x];
        if(!shape) shape=std::make_shared<const Obstacles>(Scene{{{1,sweep({},{},b.size.x),0}},{}});
        parts.push_back({b.id,0,b.pose,shape});
        valid(sites.emplace(b.id,Site{sites.size(),b.material,0,0,b.size.x,b.density,b.velocity,b.spinMomentum,{}}).second);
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
    std::vector<Rim> rims;
    SupportStep solve;
    // Close over actual transmitted loads. Then certify the trial against
    // dormant neighbours. Discard and repeat at the original accepted
    // time if any previously unloaded contact would start carrying load.
    for(size_t first=0;first<queue.size();) {
        for(;first<queue.size();++first)
            for(auto other:sites.at(queue[first]).loads) wake(other);
        trial.clear();
        rims.clear();
        std::vector<std::vector<BallPlane>> faces;
        for(auto id:work) {
            trial.push_back(sample(id));
            faces.push_back(witnesses(*fixed,trial.back(),trial.size()-1,rims,q.visits));
        }
        for(unsigned pass=0;;++pass) {
            valid(pass<64);
            ++q.passes;
            solve=contacts::settleLocal(trial,dt,gravity,faces,rows,law);
            q.iterations+=solve.iterations;
            q.candidates+=solve.candidates;
            if(!constrainRims(trial,dt,rims,faces)) break;
            for(auto &b:trial) b=sample(b.id);
        }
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
    q.frictionJ=solve.frictionJ;
    q.maxSlip=solve.maxSlip;
    q.sliding=solve.sliding;

    // Stage only changed motion and receipts. No accepted data are
    // modified until geometry, neighbour checks and allocations succeed.
    std::vector<Domain> edits;
    std::vector<Site> next;
    std::vector<DomainId> dynamic;
    next.reserve(trial.size());
    q.edges=links;
    q.contacts=loaded;
    q.edgesHit=edgesHit;
    q.corners=corners;
    q.wallImpulse=reaction;
    auto forget=[&](const Site &s) {
        q.contacts-=s.contacts;
        q.edgesHit-=s.edgesHit;
        q.corners-=s.corners;
        q.wallImpulse=q.wallImpulse-s.reaction;
    };
    for(auto id:gone) forget(sites.at(id));
    for(auto &b:trial) {
        auto &s=sites.at(b.id);
        forget(s);
        next.push_back({s.order,s.material,0,0,s.radius,s.density,b.velocity,b.spinMomentum,{}});
        // The last stopping impulse is not the next static reaction.
        if(s.velocity!=Vec{} || b.velocity!=Vec{} || s.spin!=Vec{} || b.spinMomentum!=Vec{})
            dynamic.push_back(b.id);
        if(b.pose.origin!=placements->world(b.id).origin || b.spinMomentum!=Vec{}) {
            ++q.moved;
            edits.push_back({b.id,0,b.pose,placements->get(b.id).geometry});
        }
    }
    std::vector<double> strongest(trial.size());
    for(auto &row:rows) if(row.impulse>0) {
        auto &s=next[row.a];
        ++s.contacts;
        if(row.b==contacts::wall) {
            s.reaction=s.reaction+row.normal*row.impulse;
            if(law.grip) s.reaction=s.reaction+row.tangent;
            auto start=std::lower_bound(rims.begin(),rims.end(),row.a,[](const Rim &r,size_t i){return r.body<i;});
            const Rim *best=nullptr;
            for(auto r=start;r!=rims.end() && r->body==row.a;++r)
                if(r->plane.inward==row.normal && (!best || r->plane.offset>best->plane.offset)) best=&*r;
            valid(best);
            s.edgesHit+=best->axes==2;
            s.corners+=best->axes==3;
            if(row.impulse>strongest[row.a] || (row.impulse==strongest[row.a] && best->id<s.support)) {
                strongest[row.a]=row.impulse;
                s.support=best->id;
                s.feature=best->axes;
            }
        } else {
            s.loads.push_back(trial[row.b].id);
            next[row.b].loads.push_back(trial[row.a].id);
        }
    }
    for(auto &s:next) {
        q.wallImpulse=q.wallImpulse+s.reaction;
        q.contacts+=s.contacts;
        q.edgesHit+=s.edgesHit;
        q.corners+=s.corners;
    }
    // Both endpoints of every replaced dependency are in work or gone.
    size_t before=0,after=0;
    for(auto id:gone) before+=sites.at(id).loads.size();
    for(auto id:work) before+=sites.at(id).loads.size();
    for(auto &s:next) after+=s.loads.size();
    valid(before%2==0 && after%2==0 && q.edges>=before/2);
    q.edges=q.edges-before/2+after/2;
    q.faces=q.contacts-q.edges-q.edgesHit-q.corners;
    if(law.grip) q.sticking=q.contacts-q.sliding;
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
    edgesHit=q.edgesHit;
    corners=q.corners;
    reaction=q.wallImpulse;
    links=q.edges;
    acceleration=gravity;
    interval=dt;
    time+=dt;
    return q;
}
} // namespace spatial::mechanics
