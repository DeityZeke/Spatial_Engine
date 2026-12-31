#pragma once
#include "channel.hpp"
#include "channel_flux.hpp"
#include "space_query.hpp"
#include "transfer.hpp"

namespace spatial::examples {
// Local +X runs downstream. The single rectangular material support has
// three free coordinates, surge, heave and pitch. All forces and volumes
// for a tick use the same pose and the same pre-transfer liquid.
class RiverBeam {
public:
    static constexpr unsigned n=72;
    static constexpr double width=2,dx=.5,dt=OpenChannel::dt,g=shallow::g,rho=1000;
    static constexpr Box stock{{-.75,-.1875,-.1875},{.75,.1875,.1875}};
    struct State {
        double x,y,angle,vx{},vy{},omega{};
    };
    struct Cell {
        double bed;
        Liquid water;
        double momentum;
        double velocity() const {return momentum/water.kg;}
    };
    struct Section {
        double level{},volume{};
        Vec centre{};
    };
    struct Step {
        double supportImpulse{},lift{},torque{},horizontal{},vertical{};
    };
    RiverBeam(const OpenChannel &river,const MaterialAssembly &material,State pose)
        :body(pose),mass(material.solid().inventory().mass) {
        records::valid(material.definitions().size()==1 && material.definitions()[0].support==stock &&
                       material.pieces().empty() && mass>40 && mass<200);
        for(unsigned i=0;i<n;i++) {
            double kg=river.storedKg(i),c=river.temperature(i);
            records::valid(std::abs(river.depth(i)*rho*width*dx-kg)<1e-8);
            cells[i]={river.floor(i),{kg,kg*WaterPool::specificHeat*c},kg*river.velocity(i)};
        }
        measure();
    }
    const State &motion() const {return body;}
    const Cell &cell(unsigned i) const {return cells.at(i);}
    const Section &section(unsigned i) const {return wet.at(i);}
    Rigid pose() const {return Rigid::rotation({0,0,1},body.angle,{body.x,body.y,0});}
    double kg() const {return mass;}
    double inertia() const {return mass*(1.5*1.5+.375*.375)/12;}
    Step advance() {
        auto draft=*this;
        auto step=draft.move();
        draft.measure();
        *this=draft;
        return step;
    }
    save::Bytes checkpoint() const {
        records::Writer w;
        w.put(0x314d4252);w.wide(ticks);
        for(double x:{mass,body.x,body.y,body.angle,body.vx,body.vy,body.omega})w.real(x);
        for(auto &c:cells)
            for(double x:{c.bed,c.water.kg,c.water.joules,c.momentum})w.real(x);
        records::seal(w);
        return w.data;
    }
    static RiverBeam restore(records::View bytes,RiverBeam site) {
        auto r=records::openChecked(bytes);
        records::valid(r.get()==0x314d4252);
        site.ticks=r.wide();
        records::valid(r.real()==site.mass);
        site.body={r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
        Liquid before,after;
        for(auto &c:site.cells) {
            records::valid(r.real()==c.bed);
            before.add(c.water);
            c.water={r.real(),r.real()};
            c.momentum=r.real();
            after.add(c.water);
        }
        records::valid(r.rest.empty() && std::abs(before.kg-after.kg)<1e-6 &&
                       std::abs(before.joules-after.joules)<.01);
        site.measure();
        return site;
    }
private:
    State body;
    double mass;
    records::U64 ticks{};
    std::array<Cell,n> cells;
    std::array<Section,n> wet{};
    void measure() {
        auto frame=pose();
        auto b=frame.bounds(stock);
        records::valid(b.lo.x>dx && b.hi.x<(n-1)*dx && std::abs(body.vx)<8 &&
                       std::abs(body.vy)<8 && std::abs(body.omega)<12);
        auto support=ConvexSpace::box(stock);
        for(auto &f:support.faces) {
            f.normal=frame.normal(f.normal);
            for(auto &v:f.vertices)v=frame.point(v);
        }
        for(unsigned i=0;i<n;i++) {
            auto &c=cells[i];
            c.water.validate();
            double h=c.water.kg/(rho*width*dx);
            records::valid(h>.25 && h<4 && std::abs(c.velocity())<6);
            double bare=c.bed+h;
            wet[i]={bare};
            if(i*dx>=b.hi.x || (i+1)*dx<=b.lo.x)continue;
            records::valid(b.lo.y>c.bed); // bed contact needs another solver
            auto part=support;
            if(!part.clip({-1,0,0},{dx*i,0,0}) ||
               !part.clip({1,0,0},{dx*(i+1),0,0}))continue;
            // Contraction factor <= beam breadth / channel width.
            // For a prism in this plane the +Z cap has the same XY
            // centroid as the entire submerged section.
            double y=bare;
            for(unsigned j=0;;j++) {
                records::valid(j<20);
                auto sub=part;
                if(!sub.clip({0,1,0},{0,y,0}))break;
                double volume=sub.volume();
                double next=bare+volume/(width*dx);
                if(std::abs(next-y)<1e-12) {
                    auto cap=std::find_if(sub.faces.begin(),sub.faces.end(),
                                          [](auto &f){return f.normal.z==1;});
                    records::valid(cap!=sub.faces.end());
                    auto p=cap->centre();
                    wet[i]={next,volume,{p.x,p.y,0}};
                    break;
                }
                y=next;
            }
        }
    }
    Step move() {
        records::valid(ticks<UINT64_MAX);
        Step step{};
        std::array<Liquid,n> incoming{},remaining{};
        for(unsigned i=0;i<n;i++)remaining[i]=cells[i].water;
        std::array<double,n> impulses{};
        auto depth=[&](unsigned i){return wet[i].level-cells[i].bed;};
        auto fraction=[&](unsigned i){return 1-wet[i].volume/(width*dx*depth(i));};
        // The existing shallow-water face law supplies the pressure
        // gradient at the displaced surface. Reduce transported volume
        // and advected momentum by the mean wetted fraction. A constant
        // surface at rest must remain balanced around a submerged load.
        for(unsigned j=0;j<=n;j++) {
            unsigned l=j?j-1:0,r=j==n?n-1:j;
            double a=depth(l),b=depth(r);
            double u=cells[l].velocity(),v=cells[r].velocity();
            records::valid((std::abs(u)+std::sqrt(g*a))*dt<.45*dx);
            auto f=shallow::interfaceFlux(a,b,u,v,cells[r].bed-cells[l].bed,j && j<n?1.:0.);
            double free=.5*(fraction(l)+fraction(r));
            double correction=(1-free)*.5*(f.left+f.right);
            double scale=dt*rho*width;
            if(j)impulses[l]-=scale*(f.left-correction);
            if(j<n)impulses[r]+=scale*(f.right-correction);
            step.supportImpulse+=scale*((j<n?f.right:0)-(j?f.left:0));
            if(f.q) {
                auto &donor=remaining[f.q>0?l:r];
                double kg=free*scale*std::abs(f.q);
                incoming[f.q>0?r:l].add(donor.take(kg));
            }
        }
        for(unsigned i=1;i+1<n;i++)if(wet[i].volume>0) {
            auto &s=wet[i];
            double x=s.centre.x-body.x,y=s.centre.y-body.y;
            double slope=(wet[i+1].level-wet[i-1].level)/(2*dx);
            double kg=rho*s.volume;
            double fx=kg*(3*(cells[i].velocity()-body.vx+body.omega*y)-g*slope);
            double fy=kg*(g-4*(body.vy+body.omega*x));
            step.horizontal+=fx;
            step.vertical+=fy;
            step.lift+=kg*g;
            step.torque+=x*fy-y*fx;
            impulses[i]-=fx*dt;
        }
        for(unsigned i=0;i<n;i++) {
            remaining[i].add(incoming[i]);
            cells[i].water=remaining[i];
            cells[i].momentum+=impulses[i];
        }
        body.vx+=dt*step.horizontal/mass;
        body.vy+=dt*(step.vertical/mass-g);
        body.omega+=dt*step.torque/inertia();
        body.x+=dt*body.vx;
        body.y+=dt*body.vy;
        body.angle+=dt*body.omega;
        ++ticks;
        return step;
    }
};
}
