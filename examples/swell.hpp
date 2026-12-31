#pragma once
#include "channel_flux.hpp"
#include "records.hpp"

namespace spatial::examples {
// A unit-width, closed transect. Linear long waves over a fixed bed.
// The top 25 cm and the deeper return flow share one free surface.
// Normal transport across their interface follows from continuity.
class Swell {
public:
    static constexpr double g=shallow::g,rho=1000,skin=.25;
    struct Face {double upper{},deep{};};
    struct Ledger {double work{},mix{},bottom{},impulse{};};
    explicit Swell(std::vector<double> depth,double pitch=1,double exchange=.012,double drag=.006)
        :h(std::move(depth)),dx(pitch),mix(exchange),bed(drag) {
        records::valid(h.size()>=4 && h.size()<=512 && dx>=.125 && dx<=4 &&
                       mix>=0 && mix<=.25 && bed>=0 && bed<=.25);
        for(double d:h) records::valid(d>=.5 && d<=20);
        eta.resize(h.size());
        flow.resize(h.size()+1);
    }
    unsigned size() const {return unsigned(h.size());}
    double depth(unsigned i) const {return h.at(i);}
    double rise(unsigned i) const {return eta.at(i);}
    double lower(unsigned i) const {return .5*(h.at(i-1)+h.at(i))-skin;}
    Face velocity(unsigned i) const {return flow.at(i);}
    double discharge(unsigned i) const {
        auto f=velocity(i);
        return i && i<size()?skin*f.upper+lower(i)*f.deep:0;
    }
    double upward(unsigned i) const {
        records::valid(i<size());
        auto through=[&](unsigned k){return k && k<size()?lower(k)*flow[k].deep:0;};
        return (through(i)-through(i+1))/dx;
    }
    const Ledger &ledger() const {return account;}
    double seconds() const {return time;}
    static double stress(double wind) {
        records::valid(std::abs(wind)<=16);
        return 1.2*.0015*wind*std::abs(wind);
    }
    // Implicit midpoint. Eliminate both velocities at each internal
    // face, solve the resulting tridiagonal surface balance, then
    // recover both momenta. Walls have zero normal velocity.
    void advance(std::span<const double> wind,double dt=1./60) {
        unsigned n=size();
        records::valid(dt>0 && dt<=.1 && time+dt>time && wind.size()==n-1);
        struct Response {double u,v,a,b,tau;};
        std::vector<Response> r(n);
        std::vector<double> diag(n,1.),off(n),mid=eta;
        double t=dt*.5;
        for(unsigned i=1;i<n;i++) {
            auto &p=r[i];
            p.tau=stress(wind[i-1]);
            double d=lower(i),s=t*mix;
            double a=skin+s,b=d+s+t*bed,det=a*b-s*s;
            double ru=skin*flow[i].upper+t*p.tau/rho,rv=d*flow[i].deep;
            p.u=(b*ru+s*rv)/det;
            p.v=(s*ru+a*rv)/det;
            p.a=t*g/dx*(b*skin+s*d)/det;
            p.b=t*g/dx*(s*skin+a*d)/det;
            double flux=t/dx*(skin*p.u+d*p.v);
            double k=t/dx*(skin*p.a+d*p.b);
            mid[i-1]-=flux;mid[i]+=flux;
            diag[i-1]+=k;diag[i]+=k;off[i]=-k;
        }
        for(unsigned i=1;i<n;i++) {
            double f=off[i]/diag[i-1];
            diag[i]-=f*off[i];
            mid[i]-=f*mid[i-1];
        }
        mid.back()/=diag.back();
        for(unsigned i=n-1;i>0;--i)mid[i-1]=(mid[i-1]-off[i]*mid[i])/diag[i-1];
        auto next=flow;
        Ledger receipt=account;
        for(unsigned i=1;i<n;i++) {
            auto &p=r[i];
            double diff=mid[i-1]-mid[i],u=p.u+p.a*diff,v=p.v+p.b*diff;
            next[i]={2*u-flow[i].upper,2*v-flow[i].deep};
            receipt.work+=dt*dx*p.tau*u;
            receipt.mix+=dt*dx*rho*mix*(u-v)*(u-v);
            receipt.bottom+=dt*dx*rho*bed*v*v;
            receipt.impulse+=dt*(dx*(p.tau-rho*bed*v)+rho*g*(skin+lower(i))*diff);
        }
        for(unsigned i=0;i<n;i++)mid[i]=2*mid[i]-eta[i];
        validate(mid,next,receipt);
        flow.swap(next);eta.swap(mid);account=receipt;time+=dt;
    }
    save::Bytes checkpoint() const {
        records::Writer w;
        w.put(0x314c5753);w.put(size());
        for(double x:{dx,mix,bed,time,account.work,account.mix,account.bottom,account.impulse})w.real(x);
        for(double x:h)w.real(x);
        for(double y:eta)w.real(y);
        for(unsigned i=1;i<size();i++){w.real(flow[i].upper);w.real(flow[i].deep);}
        records::seal(w);
        return w.data;
    }
    static Swell restore(records::View data,Swell site) {
        auto r=records::openChecked(data);
        records::valid(r.get()==0x314c5753 && r.get()==site.size());
        for(double x:{site.dx,site.mix,site.bed})records::valid(r.real()==x);
        site.time=r.real();
        site.account={r.real(),r.real(),r.real(),r.real()};
        records::valid(site.time>=0 && site.account.mix>=0 && site.account.bottom>=0);
        for(double x:site.h)records::valid(r.real()==x);
        for(auto &y:site.eta)y=r.real();
        for(unsigned i=1;i<site.size();i++)site.flow[i]={r.real(),r.real()};
        records::valid(r.rest.empty());
        site.validate(site.eta,site.flow,site.account);
        return site;
    }
private:
    std::vector<double> h;
    double dx,mix,bed,time{};
    std::vector<double> eta;
    std::vector<Face> flow;
    Ledger account{};
    void validate(std::span<const double> y,std::span<const Face> v,Ledger a) const {
        double total=0,twice=0,momentum=0;
        for(unsigned i=0;i<size();i++) {
            records::valid(std::abs(y[i])<.05);
            total+=y[i];
            twice+=g*y[i]*y[i];
            if(!i)continue;
            auto [u,b]=v[i];
            records::valid(std::abs(u)<.5 && std::abs(b)<.5);
            twice+=skin*u*u+lower(i)*b*b;
            momentum+=skin*u+lower(i)*b;
        }
        records::valid(std::abs(total)<1e-9 &&
                       std::abs(momentum*rho*dx-a.impulse)<1e-6*(1+std::abs(a.impulse)) &&
                       std::abs(.5*twice*rho*dx+a.mix+a.bottom-a.work)<1e-8*(1+std::abs(a.work)));
    }
};
}
