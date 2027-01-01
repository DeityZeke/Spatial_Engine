#include "terrain_water.hpp"
#include "channel_flux.hpp"

namespace spatial {
namespace {
using records::valid;
constexpr double rho=SettledBasin::density,dt=SpillField::dt;
}

Vec TerrainWater::momentum(unsigned i) const {
    valid(i<size() && ready());
    if(!dynamic())return {};
    unsigned part=region(i);
    const auto &r=motion[part];
    Current p{};
    if(r.sparse) {
        auto it=std::lower_bound(r.moving.begin(),r.moving.end(),i,
                                 [](auto &m,unsigned n){return m.index<n;});
        if(it!=r.moving.end() && it->index==i)p=it->p;
    } else p=r.dense.at(i-(part?split():0));
    return {p.x,0,p.z};
}
void TerrainWater::scaleMomentum(unsigned i,double fraction) {
    if(!dynamic())return;
    unsigned part=region(i);
    auto &r=motion[part];
    auto scale=[&](Current &p){p.x*=fraction;p.z*=fraction;};
    if(!r.sparse)scale(r.dense.at(i-(part?split():0)));
    else for(auto it=r.moving.begin();it!=r.moving.end();++it)if(it->index==i) {
        if(!fraction)r.moving.erase(it);
        else scale(it->p);
        break;
    }
}
size_t TerrainWater::currentBytes() const {
    size_t bytes=0;
    for(auto &r:motion) bytes+=sizeof(Current)*r.dense.capacity()+sizeof(Moving)*r.moving.capacity();
    return bytes;
}
void TerrainWater::publishCurrent(std::span<const Current> values) {
    std::array<Region,2> next;
    for(unsigned k=0;k<2;++k) {
        auto &r=next[k];
        auto part=values.subspan(k?split():0,k?size()-split():split());
        r.sparse=motion[k].sparse;
        if(!r.sparse)r.dense.assign(part.begin(),part.end());
        else {
            auto moving=[](Current p){return p.x!=0 || p.z!=0;};
            r.moving.reserve(std::count_if(part.begin(),part.end(),moving));
            unsigned index=k?split():0;
            for(auto p:part) {
                if(moving(p))r.moving.push_back({index,p});
                ++index;
            }
        }
    }
    motion=std::move(next);
}
void TerrainWater::reduce(unsigned part,bool enable) {
    valid(dynamic() && ready() && part<2);
    if(motion[part].sparse==enable)return;
    std::vector<Current> values(size());
    for(unsigned i=0;i<size();++i) {
        auto p=momentum(i);
        values[i]={p.x,p.z};
    }
    motion[part].sparse=enable;
    try {publishCurrent(values);}
    catch(...) {motion[part].sparse=!enable;throw;}
}

void TerrainWater::advanceCurrent() {
    valid(flow.tick<UINT64_MAX);
    if(flow.settled) {++flow.tick;return;}
    // Resolved unit columns. Reuse W6d hydrostatic reconstruction on both
    // axes. A face transfers old liquid once. Tangential momentum follows
    // the donor. The two normal impulses include reaction from the bed.
    struct Stage {Liquid left,in;Current p,u;};
    std::vector<Stage> stage(size());
    std::vector<Current> p(size());
    auto pools=flow.pools;
    for(unsigned i=0;i<size();++i) {
        auto v=momentum(i);
        p[i]={v.x,v.z};
    }
    auto falling=flow.packets;
    for(auto &f:falling)++f.age;
    // At most one net rate and one new falling receipt per face per tick.
    std::vector<double> transfer(flow.edges.size());
    std::vector<Flight> jets;
    std::vector<WaterFlow> rates;
    for(double remaining=dt;remaining>0;) {
        double maxWave=0;
        for(unsigned i=0;i<size();++i) {
            auto &s=stage[i];
            s={pools[i].water,{},p[i],{}};
            if(double kg=s.left.kg) {
                s.u={p[i].x/kg,p[i].z/kg};
                maxWave=std::max(maxWave,std::max(std::abs(s.u.x),std::abs(s.u.z))+
                                         std::sqrt(shallow::g*kg/rho));
            }
        }
        // The channel CFL bound split across two axes.
        double step=maxWave?std::min(remaining,.21/maxWave):remaining;
        valid(step>0 && std::isfinite(maxWave));
        for(unsigned k=0;k<flow.edges.size();++k) {
            auto [a,b]=flow.edges[k];
            auto &left=pools[a],&right=pools[b];
            if(!left.water.kg && !right.water.kg)continue;
            bool x=b==a+1;
            auto n=x?&Current::x:&Current::z, t=x?&Current::z:&Current::x;
            auto &l=stage[a],&r=stage[b];
            auto f=shallow::interfaceFlux(left.volume(),right.volume(),l.u.*n,r.u.*n,
                                          right.bed-left.bed,1.);
            unsigned from=f.q>=0?a:b,to=f.q>=0?b:a;
            double drop=pools[from].bed-pools[to].height();
            bool freeFall=drop>.75 && f.q!=0;
            // The unsupported sheet hands off to the existing ballistic
            // receipt. Impact is inelastic. Never push a dry receiver with
            // an impulse from a parcel that has not arrived.
            if(!freeFall || from==a)l.p.*n-=step*rho*f.left;
            if(!freeFall || from==b)r.p.*n+=step*rho*f.right;
            if(!f.q)continue;
            auto &src=stage[from],&dst=stage[to];
            auto q=src.left.take(step*rho*std::abs(f.q));
            transfer[k]+=(from==a?1:-1)*q.kg;
            double tangent=q.kg*(src.u.*t);
            src.p.*t-=tangent;
            if(!freeFall) {
                dst.in.add(q);
                dst.p.*t+=tangent;
            } else {
                if(jets.empty())jets.resize(flow.edges.size());
                auto &jet=jets[k];
                if(!jet.m3)jet={from,to,0,pools[from].bed,drop,0,0};
                jet.m3+=q.kg/rho;
                jet.joules+=q.joules;
            }
        }
        for(unsigned i=0;i<size();++i) {
            auto &s=stage[i];
            s.left.add(s.in);
            pools[i].water=s.left;
            valid(std::abs(s.p.x)<=128*s.left.kg && std::abs(s.p.z)<=128*s.left.kg);
            p[i]=s.p;
        }
        remaining-=step;
    }
    bool quiet=true;
    for(unsigned k=0;k<transfer.size();++k) {
        if(!jets.empty() && jets[k].m3)falling.push_back(jets[k]);
        if(!transfer[k])continue;
        auto [a,b]=flow.edges[k];
        if(transfer[k]<0)std::swap(a,b);
        rates.push_back({a,b,std::abs(transfer[k])/(rho*dt)});
        quiet=false;
    }
    for(auto v:p)if(v.x || v.z)quiet=false;
    publishCurrent(p);
    flow.rates.swap(rates);
    flow.pools.swap(pools);
    flow.packets.swap(falling);
    flow.settled=quiet && flow.packets.empty();
    ++flow.tick;
    flow.land();
}
} // namespace spatial
