#include "block_motion.hpp"

namespace spatial::mechanics {
namespace {
using records::valid;
constexpr double skin=1e-9;
constexpr unsigned capacity=BlockRig::limit;
using Bodies=std::span<Block>;
using Speeds=std::array<double,capacity>;

double kinetic(const Block &b) {return .5*b.mass()*dot(b.velocity,b.velocity);}
double energy(const Block &b,double g) {return kinetic(b)+b.mass()*g*b.centre.y;}
bool sharedLane(const Block &a,const Block &b) {
    return !(a.fixed && b.fixed) && std::abs(a.centre.z-b.centre.z)<(a.size.z+b.size.z)*.5;
}

// Sweep open intervals during constant-velocity drift. A face already
// touching is handled by projection before drift. No point-only support.
double nextHit(Bodies bodies,double until,BlockStep &stats) {
    for(auto &a:bodies) for(auto &b:bodies) {
        if(&a==&b) break;
        ++stats.pairs;
        if(!sharedLane(a,b)) continue;
        auto d=b.centre-a.centre,v=b.velocity-a.velocity,r=(a.size+b.size)*.5;
        // A simultaneous corner entry has no unique face normal. Fail
        // closed for the bounded reference, even if it would exit this step.
        auto corner=[&](Vec p) {
            if(std::abs(std::abs(p.x)-r.x)<=skin && std::abs(std::abs(p.y)-r.y)<=skin)
                valid(p.x*v.x>=0 || p.y*v.y>=0);
        };
        corner(d);
        for(int k=0;k<2;++k) {
            if(std::abs(d[k])<=r[k]+skin || d[k]*v[k]>=0) continue;
            double t=(std::abs(d[k])-r[k])/std::abs(v[k]);
            if(t<=until) {
                corner(d+v*t);
                if(std::abs(d[1-k]+t*v[1-k])<r[1-k]-skin) until=t;
            }
        }
    }
    return until;
}
struct Row {
    unsigned a,b; // negative and positive side of the plane
    double low{},high{},impulse{};
    bool tangent{},sliding{};
};

// Project together until the whole set is consistent. Only collapse a
// component to zero if an active equality connects it to a fixed support.
void project(std::span<Row> rows,Speeds &speed,const Speeds &inverse,BlockStep &stats) {
    stats.rows+=unsigned(rows.size());
    if(rows.empty()) return;
    double scale=0;
    for(double u:speed) scale=std::max(scale,std::abs(u));
    for(int pass=0;;++pass) {
        valid(pass<1024);
        ++stats.iterations;
        double change=0;
        for(auto &q:rows) {
            double inv=inverse[q.a]+inverse[q.b];
            double requested=q.impulse+(speed[q.a]-speed[q.b])/inv;
            double next=std::clamp(requested,q.low,q.high);
            double delta=next-q.impulse;
            speed[q.a]-=delta*inverse[q.a];
            speed[q.b]+=delta*inverse[q.b];
            q.impulse=next;
            change=std::max(change,std::abs(delta)*inv);
        }
        if(change<=scale*1e-13) break;
    }
    std::array<bool,capacity> held{};
    for(unsigned i=0;i<capacity;++i) held[i]=inverse[i]==0;
    for(unsigned k=0;k<capacity;++k) {
        bool changed=false;
        for(auto &q:rows) if(q.impulse>q.low && q.impulse<q.high && held[q.a]!=held[q.b]) {
            held[q.a]=held[q.b]=true;
            changed=true;
        }
        if(!changed) break;
    }
    for(unsigned i=0;i<capacity;++i) if(held[i]) speed[i]=0;
}

struct Solver {
    Bodies bodies;
    std::span<BlockLoad> loads;
    Track track;
    BlockStep &stats;

    void kick(double dt) {
        Speeds x{},y{},inverse{},before{};
        double initial=0;
        for(unsigned i=0;i<bodies.size();++i) {
            auto &b=bodies[i];
            initial+=kinetic(b);
            before[i]=b.velocity.x;
            x[i]=before[i];
            y[i]=b.velocity.y;
            if(!b.fixed) inverse[i]=1/b.mass();
            if(dt==0) continue;
            double wind=0;
            if(track.airDensity>0) {
                Panel face{{},{0,b.size.y,0},{0,0,b.size.z},b.size.x,b.density,1.2};
                wind=surfaceLoad({&face,1},{b.centre},b.velocity,{},[&](Vec){
                    return Air{{track.wind,0,0},track.airDensity};
                }).force.x;
                loads[i].wind+=wind*dt;
            }
            if(!b.fixed) {
                x[i]+=dt*(b.force.x+wind)*inverse[i];
                y[i]+=dt*(b.force.y*inverse[i]-track.gravity);
            }
        }
        constexpr unsigned pairs=capacity*(capacity-1)/2;
        std::array<Row,pairs> up,across;
        unsigned n=0,m=0;
        for(unsigned i=0;i<bodies.size();++i) for(unsigned j=0;j<i;++j) {
            auto &a=bodies[i],&b=bodies[j];
            ++stats.pairs;
            if(!sharedLane(a,b)) continue;
            auto d=b.centre-a.centre,r=(a.size+b.size)*.5;
            double ox=r.x-std::abs(d.x),oy=r.y-std::abs(d.y);
            valid(std::min(ox,oy)<=skin);
            if(ox>skin && oy>=-skin) up[n++]={d.y>0?i:j,d.y>0?j:i,0,INFINITY};
            if(oy>skin && ox>=-skin) across[m++]={d.x>0?i:j,d.x>0?j:i,0,INFINITY};
        }
        project({up.data(),n},y,inverse,stats);
        for(unsigned k=0;k<n;++k) {
            auto &q=up[k];
            if(!q.impulse) continue;
            loads[q.a].carried+=q.impulse;
            loads[q.b].support+=q.impulse;
            double mu=before[q.a]==before[q.b]?track.grip:track.slide;
            if(mu) across[m++]={q.a,q.b,-mu*q.impulse,mu*q.impulse,0,true};
        }
        // Start at static limits. If a contact must slide, solve again
        // under its kinetic bound, retaining the other contacts' loads.
        auto freeX=x;
        for(;;) {
            x=freeX;
            for(unsigned k=0;k<m;++k) across[k].impulse=0;
            project({across.data(),m},x,inverse,stats);
            bool retry=false;
            for(unsigned k=0;k<m;++k) {
                auto &q=across[k];
                if(q.tangent && !q.sliding && track.grip>track.slide && before[q.a]==before[q.b] &&
                   std::abs(q.impulse)==q.high && q.high>0 && x[q.a]!=x[q.b]) {
                    q.sliding=true;
                    q.high*=track.slide/track.grip;
                    q.low=-q.high;
                    retry=true;
                }
            }
            if(!retry) break;
        }
        for(unsigned k=0;k<m;++k) {
            auto &q=across[k];
            if(q.tangent) {
                loads[q.a].friction-=q.impulse;
                loads[q.b].friction+=q.impulse;
                if(dt) stats.slidingLoss+=.5*q.impulse*((before[q.a]-before[q.b])+(x[q.a]-x[q.b]));
            } else {
                loads[q.a].side-=q.impulse;
                loads[q.b].side+=q.impulse;
            }
        }
        double final=0;
        for(unsigned i=0;i<bodies.size();++i) {
            auto &b=bodies[i];
            b.velocity={x[i],y[i],0};
            final+=kinetic(b);
        }
        if(!dt && initial>final) {
            stats.impactLoss+=initial-final;
            ++stats.impacts;
        }
    }
};
}

Vec Block::inertia() const {
    double x=size.x*size.x,y=size.y*size.y,z=size.z*size.z;
    return Vec{y+z,x+z,x+y}*(mass()/12);
}
BlockRig::BlockRig(std::span<const Block> input,Track t):surface(t) {
    valid(!input.empty() && input.size()<=limit);
    count=unsigned(input.size());
    std::copy(input.begin(),input.end(),blocks.begin());
    validate();
}
void BlockRig::validate() const {
    valid(surface.gravity>=0 && surface.gravity<=100 && surface.grip>=surface.slide &&
          surface.slide>=0 && surface.grip<=2 && std::abs(surface.wind)<=100 &&
          surface.airDensity>=0 && surface.airDensity<=10);
    for(auto &a:bodies()) {
        valid(length(a.centre)<1e5 && a.size.x>=.001 && a.size.y>=.001 && a.size.z>=.001 &&
              length(a.size)<100 && a.density>=1 && a.density<=1e5 && a.mass()>=1e-5 &&
              length(a.velocity)<=200 && a.velocity.z==0 && length(a.force)<=1e6 && a.force.z==0 &&
              (!a.fixed || a.velocity==Vec{}));
        for(auto &b:bodies()) {
            if(&a==&b) break;
            if(!sharedLane(a,b)) continue;
            auto d=a.centre-b.centre,r=(a.size+b.size)*.5;
            valid(std::min(r.x-std::abs(d.x),r.y-std::abs(d.y))<=skin);
        }
    }
}
BlockLoad BlockRig::load(unsigned i) const {
    valid(i<count);
    return loads[i];
}
void BlockRig::invalidate() {
    validate();
    asleep=sampled=false;
    loads={};
}
void BlockRig::replace(unsigned i,Block b) {
    valid(i<count);
    auto updated=*this;
    updated.blocks[i]=b;
    updated.invalidate();
    *this=updated;
}
void BlockRig::configure(Track t) {
    if(t==surface) return;
    auto updated=*this;
    updated.surface=t;
    updated.invalidate();
    *this=updated;
}
void BlockRig::interval(double h,BlockStep &stats) {
    ++stats.intervals;
    Solver solve{{blocks.data(),count},{loads.data(),count},surface,stats};
    auto old=blocks;
    Speeds wind{};
    for(unsigned i=0;i<count;++i) wind[i]=loads[i].wind;
    // Initial contact can already have an approaching velocity.
    if(stats.intervals==1) solve.kick(0);
    solve.kick(.5*h);
    double left=h;
    for(unsigned event=0;left>0;++event) {
        valid(event<32);
        double dt=nextHit(solve.bodies,left,stats);
        for(auto &b:solve.bodies) b.centre=b.centre+b.velocity*dt;
        left-=dt;
        if(left>0) solve.kick(0);
    }
    // Resolve arrival exactly at the tick boundary before the second kick.
    solve.kick(0);
    solve.kick(.5*h);
    for(unsigned i=0;i<count;++i) {
        Vec move=blocks[i].centre-old[i].centre;
        stats.work+=dot(move,blocks[i].force)+move.x*(loads[i].wind-wind[i])/h;
        if(old[i].velocity!=Vec{} || blocks[i].velocity!=Vec{} || move!=Vec{}) asleep=false;
    }
    validate();
}
void BlockRig::restUntil(double seconds) {
    valid(asleep && seconds>=time && seconds+1./60>seconds);
    time=seconds;
}
BlockStep BlockRig::advance(double dt) {
    valid(dt>=1e-9 && dt<=.1 && time+dt>time);
    if(asleep) {
        time+=dt;
        BlockStep result{};
        result.retained=true;
        return result;
    }
    auto next=*this;
    next.asleep=true;
    next.loads={};
    BlockStep result{};
    unsigned steps=unsigned(std::ceil(dt*240));
    for(unsigned i=0;i<steps;++i) next.interval(dt/steps,result);
    result.residual=result.work-result.impactLoss-result.slidingLoss;
    for(unsigned i=0;i<count;++i) {
        auto &q=next.loads[i];
        q={q.support/dt,q.carried/dt,q.friction/dt,q.side/dt,q.wind/dt};
        result.residual+=energy(blocks[i],surface.gravity)-energy(next.blocks[i],surface.gravity);
    }
    next.sampled=true;
    next.time+=dt;
    *this=next;
    return result;
}
save::Bytes BlockRig::checkpoint() const {
    records::Writer w;
    w.put(0x314b4c42); // BLK1
    w.put(count);
    w.real(time);
    for(double x:{surface.gravity,surface.grip,surface.slide,surface.wind,surface.airDensity}) w.real(x);
    for(auto &b:bodies()) {
        w.vec(b.centre);w.vec(b.size);w.real(b.density);
        w.vec(b.velocity);w.vec(b.force);w.put(b.fixed);
    }
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
BlockRig BlockRig::restore(records::View data) {
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314b4c42);
    auto n=r.get();
    valid(n>=1 && n<=limit);
    double elapsed=r.real();
    valid(elapsed>=0 && elapsed+1./60>elapsed);
    Track t{r.real(),r.real(),r.real(),r.real(),r.real()};
    std::array<Block,limit> b{};
    for(unsigned i=0;i<n;++i) {
        b[i]={r.vec(),r.vec(),r.real(),r.vec(),r.vec()};
        unsigned fixed=r.get();
        valid(fixed<=1);
        b[i].fixed=fixed;
    }
    valid(r.rest.empty());
    BlockRig result({b.data(),n},t);
    result.time=elapsed;
    return result;
}
} // namespace spatial::mechanics
