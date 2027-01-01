#include "moving_material.hpp"
#include "checkpoint.hpp"

namespace spatial::mechanics {
namespace {
constexpr Vec up{0,1,0};
bool upright(const Rigid &p) {
    // Rotation around Y can round the axial component one ulp away
    // from unity even when both transverse components are exactly zero.
    return p.y.y>0 && p.y.x==0 && p.y.z==0 && p.x.y==0 && p.z.y==0;
}
void require(bool ok) {
    if(!ok) throw std::invalid_argument("unsupported material motion");
}
double energy(Vec v,double rate,const CompoundMass &m) {
    return .5*(dot(v,v)*m.kg+rate*rate*m.diagonal.y);
}
// All moving parts are upright extrusions. The horizontal radius bounds
// every yaw angle. Reject partial support instead of assuming an infinite
// plane at a ledge or guessing a tipping response.
std::optional<double> support(const Domains &fixed,Box sweep,double bottom,MaterialStep &q,
                              const auto &moving) {
    auto items=fixed.candidates(sweep,256);
    require(items.has_value());
    q.candidates+=items->size();
    std::optional<double> top;
    for(const auto &[id,item]:*items) {
        const auto &pose=fixed.world(id);
        require(!moving.contains(id) && !std::holds_alternative<Triangle>(item.shape) && upright(pose));
        auto b=item.bounds();
        auto region=Rigid{}.relativeTo(pose).bounds(sweep);
        require(b.hi.y+pose.origin.y<=bottom+1e-10 &&
                b.lo.x<=region.lo.x && b.hi.x>=region.hi.x &&
                b.lo.z<=region.lo.z && b.hi.z>=region.hi.z);
        double y=b.hi.y+pose.origin.y;
        if(!top || *top<y) top=y;
    }
    return top;
}
}
MovingMaterial::State MovingMaterial::derive(DomainId id) const {
    auto m=compoundMass(material,id);
    auto &part=material.part(id);
    require(upright(part.body.pose()) && m.diagonal.y>0);
    auto base=part.fragments.front().support;
    double radius=0;
    for(auto [b,source]:part.fragments) {
        require(b.lo.y==base.lo.y && b.hi.y==base.hi.y);
        for(double x:{b.lo.x,b.hi.x})
            for(double z:{b.lo.z,b.hi.z})
                radius=std::max(radius,std::hypot(x-m.centre.x,z-m.centre.z));
    }
    return {m,{},0,radius,(base.hi.y-base.lo.y)*.5};
}
MovingMaterial::MovingMaterial(MaterialAssembly stock,std::uint64_t ticks)
    :material(std::move(stock)),counter(ticks) {
    auto root=material.solid().body.field().domain;
    motion.emplace(root,derive(root));
    for(const auto &[id,part]:material.pieces()) motion.emplace(id,derive(id));
}
MovingMaterial::MovingMaterial(MaterialAssembly stock,Vec velocity,double rate)
    :MovingMaterial(std::move(stock),0) {
    require(motion.size()==1);
    auto &s=motion.begin()->second;
    s.velocity=velocity;
    s.rate=rate;
    require(std::isfinite(kinetic()));
}
double MovingMaterial::kinetic() const {
    double result=0;
    for(auto &[id,s]:motion) result+=energy(s.velocity,s.rate,s.inertia);
    return result;
}
size_t MovingMaterial::storageBytes() const {
    // Tracked payload only. Excludes map nodes, allocation overhead,
    // retained external snapshots, fixed terrain and shared placement tree.
    size_t bytes=sizeof(*this)+material.definitions().size_bytes()+
        motion.size()*sizeof(decltype(motion)::value_type);
    for(const auto &[id,s]:motion) {
        const auto &part=material.part(id);
        if(&part!=&material.solid()) bytes+=sizeof(SolidPart);
        bytes+=part.fragments.capacity()*sizeof(Fragment)+part.scene.items.capacity()*sizeof(Item)+
               part.body.storageBytes()-sizeof(ThermalBody)+
               part.body.snapshot()->get(id).geometry->storageBytes();
    }
    return bytes;
}

std::optional<Box> MovingMaterial::supportedFootprint(const Domains &fixed,double dt,double g,
                                                       MaterialStep &q) const {
    require(motion.size()==1 && dt>0 && dt<=1 && g>0 && std::isfinite(g));
    const auto &[id,s]=*motion.begin();
    if(s.velocity!=Vec{} || s.rate!=0) return {};
    auto p=centre(id);
    Vec extent{s.radius+1e-9,s.halfHeight+.5*g*dt*dt+1e-9,s.radius+1e-9};
    Box footprint{p-extent,p+extent};
    auto plane=support(fixed,footprint,p.y-s.halfHeight,q,motion);
    if(!plane || p.y-*plane!=s.halfHeight) return {};
    return footprint;
}

void MovingMaterial::cut(Revision expected,DomainId part,Box local,DomainId newId,EditBudget budget) {
    require(expected==revision() && motion.contains(part));
    // Only a topology edit stages the complete owner. A failed material
    // cut or a shape outside the motion contract leaves no partial edit.
    auto staged=*this;
    staged.material.cutFrom(part,local,newId,nullptr,budget);
    const auto &pose=material.part(part).body.pose();
    Vec v=velocity(part);
    double omega=yawRate(part);
    Vec p{},angularChange=up*(-angular(part));
    double scale=1;
    for(auto id:{part,newId}) {
        auto child=staged.derive(id);
        auto d=pose.direction(child.inertia.centre-mass(part).centre);
        child.velocity=v+cross(up*omega,d);
        child.rate=omega;
        auto impulse=child.velocity*child.inertia.kg;
        auto spin=up*(omega*child.inertia.diagonal.y);
        p=p+impulse;
        angularChange=angularChange+spin+cross(d,impulse);
        scale+=length(impulse)*(1+length(d))+length(spin);
        staged.motion.insert_or_assign(id,child);
    }
    require(length(momentum(part)-p)+length(angularChange)<=1e-10*scale && std::isfinite(scale));
    for(auto &[id,s]:staged.motion) s.inertia.revision=staged.revision();
    require(std::abs(staged.kinetic()-kinetic())<=1e-10*(1+kinetic()));
    static_assert(std::is_nothrow_move_assignable_v<MovingMaterial>);
    *this=std::move(staged);
}

MaterialStep MovingMaterial::step(Revision expected,double dt,Vec gravity,
                                 std::shared_ptr<const Domains> fixed,const Journal &history,
                                 std::span<const AppliedLoad> loads) {
    require(expected==revision() && counter!=std::numeric_limits<std::uint64_t>::max() &&
            fixed && fixed->revision()==history.revision() && (!prior ||
            fixed==prior || fixed->revision()>prior->revision()) &&
            dt>=1e-9 && dt<=1 && std::isfinite(length(gravity)));
    for(auto &[id,w,j,yaw]:loads)
        require(motion.contains(id) && w.moment.x==0 && w.moment.z==0 &&
                std::isfinite(length(w.force)+length(w.moment)+length(j)+std::abs(yaw)));
    MaterialStep q;
    auto next=motion;
    std::vector<std::pair<DomainId,Rigid>> edits;
    for(auto &[id,s]:next) {
        Wrench load;
        Vec impulse{};
        double yawImpulse=0;
        for(auto &[owner,w,j,yaw]:loads) if(owner==id) {
            load.force=load.force+w.force;
            load.moment.y+=w.moment.y;
            impulse=impulse+j;
            yawImpulse+=yaw;
        }
        const bool unforced=load.force==Vec{} && !load.moment.y && impulse==Vec{} && !yawImpulse;
        if(s.asleep && unforced && gravity==priorGravity && dt==priorDt && prior &&
           !history.affects(prior->revision(),0,{Channel::geometry,Channel::pose,Channel::availability},s.coverage)) {
            ++q.reused;
            ++q.contacts;
            q.normalImpulse-=gravity.y*s.inertia.kg*dt;
            continue;
        }
        ++q.solved;
        const auto &m=s.inertia;
        auto centre0=centre(id),v=velocity(id)+impulse*(1/m.kg);
        s.rate+=yawImpulse/m.diagonal.y;
        Vec a=gravity+load.force*(1/m.kg);
        // Bound translational extrema including reversals within the step.
        auto travel=[&](int i){return std::abs(v[i])*dt+.5*std::abs(a[i])*dt*dt+1e-9;};
        Vec extent{s.radius+travel(0),s.halfHeight+travel(1),s.radius+travel(2)};
        s.coverage={centre0-extent,centre0+extent};
        auto plane=support(*fixed,s.coverage,centre0.y-s.halfHeight,q,motion);
        // Temporary translation control. Only mass, COM and half height
        // enter the full-face frictionless normal problem. Spin about Y
        // decouples and uses the actual compound inertia below.
        Body3 control{id,1,Solid::box,{1,2*s.halfHeight,1},m.kg/(2*s.halfHeight),{centre0},v};
        BodyContact hit{};
        if(plane) hit=control.onPlane(dt,a,up,*plane,{});
        else control.fly(dt,a);
        q.impacts+=hit.hits;
        q.contacts+=hit.normalImpulse>0;
        q.normalImpulse+=hit.normalImpulse;
        q.lossJ+=hit.lossJ+hit.captureJ;
        s.asleep=unforced && hit.supported && !hit.hits && !s.rate &&
                 v==Vec{} && control.velocity==Vec{} && centre0==control.pose.origin;
        if(s.asleep) continue;
        auto pose=material.part(id).body.pose();
        double acceleration=load.moment.y/m.diagonal.y;
        double angle=(s.rate+.5*dt*acceleration)*dt;
        if(angle) {
            pose=Rigid::rotation(up,std::atan2(-pose.x.z,pose.x.x)+angle);
            pose.y=up;
            pose.origin=control.pose.origin-pose.direction(m.centre);
        } else pose.origin=pose.origin+(control.pose.origin-centre0);
        if(angle || control.pose.origin!=centre0) edits.emplace_back(id,pose);
        // Retain velocities directly. Converting momentum back to speed
        // every tick could separate two co-moving parts by a rounding ulp.
        s.rate+=dt*acceleration;
        s.velocity=control.velocity;
        require(std::isfinite(energy(s.velocity,s.rate,m)));
    }
    if(!edits.empty()) material.placeBatch(expected,edits);
    for(auto &[id,s]:next) s.inertia.revision=revision();
    motion.swap(next);
    prior=std::move(fixed);
    priorGravity=gravity;
    priorDt=dt;
    ++counter;
    return q;
}

save::Bytes MovingMaterial::checkpoint() const {
    records::Writer w;
    w.put(0x31564f4d); // MOV1
    for(auto &[id,s]:motion) {
        w.wide(id);
        w.vec(s.velocity);
        w.real(s.rate);
    }
    return MaterialCheckpoint{material,counter,std::move(w.data)}.encode();
}
MovingMaterial MovingMaterial::restore(records::View data) {
    auto saved=MaterialCheckpoint::decode(data);
    records::Reader r{saved.application};
    require(r.get()==0x31564f4d);
    MovingMaterial restored(std::move(saved.material),saved.ticks);
    for(auto &[id,s]:restored.motion) {
        require(r.wide()==id);
        s.velocity=r.vec();
        s.rate=r.real();
    }
    require(r.rest.empty() && std::isfinite(restored.kinetic()));
    return restored;
}
} // namespace spatial::mechanics
