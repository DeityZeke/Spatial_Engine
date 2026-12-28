#include "drift_log.hpp"

namespace spatial::examples {
namespace {
using records::valid;
using Log=DriftLog;
constexpr double dt=OpenChannel::dt,rho=SettledBasin::density,g=9.81;
constexpr Vec up{0,1,0};
constexpr Vec size= {1.5,.375,.375};
mechanics::MovingMaterial timber(unsigned selector) {
    valid(selector<std::size(Log::densities));
    double density=Log::densities[selector];
    // Equal release pose for every material. At the initial 0.75 m
    // water depth the lightest stock is already in equilibrium.
    double bottom=1.75-size.y*Log::densities[0]/rho;
    MaterialAssembly stock(SolidGeometry::grid,Log::id,Rigid::rotation(up,.72,{31,bottom,12}),
                           {{Log::stock,density,1700,.13,12}},0);
    return {std::move(stock),{},0};
}
struct Section {
    double lift{},drag{},vertical{},moment{};
};
// Sample along both horizontal material axes. The guide takes the side
// force and tilt moments, leaving X, Y and yaw as degrees of freedom.
Section sample(const OpenChannel &water,const mechanics::MovingMaterial &log) {
    auto &frame=log.stock().solid().body.pose();
    auto v=log.velocity(Log::id);
    auto omega=log.yawRate(Log::id);
    Section result;
    constexpr int nx=16,nz=4;
    for(int i=0;i<nx;++i) for(int j=0;j<nz;++j) {
        auto r=frame.direction({size.x*((i+.5)/nx-.5),0,size.z*((j+.5)/nz-.5)});
        double x=frame.origin.x+r.x;
        valid(x>=0 && x<Tailwater::length);
        double wet=std::clamp(water.level(unsigned(x))-frame.origin.y,0.,size.y);
        double mass=rho*wet*size.x*size.z/(nx*nz);
        double fx=mass*3.*(water.velocity(unsigned(x))-v.x-omega*r.z);
        double fz=mass*3.*omega*r.x;
        result.lift+=g*mass;
        result.drag+=fx;
        result.moment+=r.z*fx-r.x*fz;
        result.vertical-=mass*4.*v.y;
    }
    result.vertical+=result.lift;
    return result;
}
double radiusX(const Rigid &pose) {
    return std::abs(pose.x.x)*size.x*.5+std::abs(pose.z.x)*size.z*.5;
}
// Project each corner's drift against the fixed screen. Parallel impulses
// on opposite ends can carry a broadside load without a spurious spin.
void screen(const Rigid &pose,double kg,double inertia,double &vx,double &omega) {
    struct Row {double z,gap,impulse;};
    std::array<Row,4> corners{};
    unsigned i=0;
    for(double x:{Log::stock.lo.x,Log::stock.hi.x}) for(double z:{Log::stock.lo.z,Log::stock.hi.z}) {
        auto r=pose.direction({x,0,z});
        corners[i++]={r.z,std::max(0.,pose.origin.x+r.x-Log::face),0};
    }
    for(unsigned iter=0;iter<64;++iter) {
        double error=0;
        for(auto &c:corners) {
            double normal=vx+omega*c.z+c.gap/dt;
            double delta=std::max(-c.impulse,-normal/(1/kg+c.z*c.z/inertia));
            c.impulse+=delta;
            vx+=delta/kg;
            omega+=c.z*delta/inertia;
            error=std::max(error,std::abs(delta));
        }
        if(error<1e-11) return;
    }
    throw std::invalid_argument("screen contact iteration limit");
}
}

DriftLog::DriftLog(unsigned preset,bool couple)
    :flow(Tailwater{}.water),body(timber(preset)),bed(Tailwater::bed()),kind(preset),feedback(couple) {
    lift=sample(flow.channel(),body).lift;
}
double DriftLog::yaw() const {
    const auto &pose=body.stock().solid().body.pose();
    return std::atan2(-pose.x.z,pose.x.x);
}
double DriftLog::gap() const {
    const auto &pose=body.stock().solid().body.pose();
    return pose.origin.x-radiusX(pose)-face;
}
void DriftLog::step() {
    auto pose=body.stock().solid().body.pose();
    auto hydro=sample(flow.channel(),body);
    lift=hydro.lift;
    drag=hydro.drag;
    // Hydraulic feedback is a projected immersed area at the screen.
    // The same bed and liquid inventories still own the reach. No
    // displaced-volume debit or drag momentum is applied to the water.
    obstruction=0;
    if(boom() && gap()<=.025) {
        const auto &reach=flow.channel();
        double width=size.x*std::abs(pose.x.z)+size.z*std::abs(pose.z.z);
        double depth=reach.depth(face);
        double wet=std::clamp(reach.level(face)-pose.origin.y,0.,size.y);
        if(depth) obstruction=width*wet/(depth*Tailwater::width);
    }
    flow.gate(face,feedback?1-obstruction:1);
    flow.advance();

    // Apply horizontal drag as an impulse, then a dissipative constraint.
    // Vertical acceleration and any bed impact use the material solver.
    double kg=body.mass(id).kg,inertia=body.mass(id).diagonal.y;
    double x0=body.velocity(id).x,w0=body.yawRate(id);
    double freeX=x0+dt*drag/kg,freeW=w0+dt*hydro.moment/inertia;
    double vx=freeX,w=freeW;
    if(boom()) screen(pose,kg,inertia,vx,w);
    double dissipated=.5*(kg*(freeX*freeX-vx*vx)+inertia*(freeW*freeW-w*w));
    valid(dissipated>=-1e-9);
    skidLoss+=std::max(0.,dissipated);
    reaction=kg*(vx-freeX)/dt;
    mechanics::AppliedLoad load{id,{up*hydro.vertical,{}},{kg*(vx-x0),0,0},inertia*(w-w0)};
    auto q=body.step(body.revision(),dt,{0,-g,0},bed,changes,{&load,1});
    groundLoss+=q.lossJ;
    auto next=body.stock().solid().body.pose();
    work+=.5*dt*((freeX+x0)*drag+(freeW+w0)*hydro.moment)+hydro.vertical*(next.origin.y-pose.origin.y);
    valid((!boom() || gap()>=-1e-9) && next.origin.x>=radiusX(next) &&
          next.origin.x+radiusX(next)<=Tailwater::length);
}
void DriftLog::advance() {
    if(finished()) return;
    auto next=*this;
    next.step();
    static_assert(std::is_nothrow_move_assignable_v<DriftLog>);
    *this=std::move(next);
}
const char *DriftLog::key(int k) {
    if(k=='K' || k=='R') {
        *this=DriftLog((kind+(k=='K'))%std::size(densities),feedback);
        return "Drift reset";
    }
    if(k=='X') {
        if(!boom()) return "Screen already removed";
        removed=unsigned(body.ticks())+1;
        flow.gate(face,1.);
        obstruction=reaction=0;
        return "Screen removed";
    }
    return nullptr;
}
save::Bytes DriftLog::checkpoint() const {
    records::Writer w;
    w.put(0x31474f4c); // LOG1
    w.put(kind);w.put(unsigned(body.ticks()));w.put(removed);w.put(feedback);
    records::seal(w);
    return std::move(w.data);
}
DriftLog DriftLog::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x31474f4c);
    auto preset=r.get(),count=r.get(),removed=r.get(),couple=r.get();
    valid(r.rest.empty() && count<=duration && removed<=count+1 && couple<=1);
    DriftLog result(preset,couple!=0);
    for(unsigned i=0;i<=count;++i) {
        if(removed==i+1) result.key('X');
        if(i<count) result.step();
    }
    return result;
}
} // namespace spatial::examples
