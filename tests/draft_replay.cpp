// AIR-10..15. Controlled atmospheric trials along the Crown to Dry Fork bearing.
#include "../benchmarks/allocation_meter.hpp"
#include "terrain.hpp"
#include "condensed_air.hpp"
#include "drift_air.hpp"
#include "fuel.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Air=IndependentAir;
using Panels=std::shared_ptr<const AirPanels>;
using GasGrid=FlowParcelGrid;
using R=SharedAir::Resolution;
constexpr double dt=.05,t=1./32;
constexpr Vec ex{1,0,0},ey{0,1,0},ez{0,0,1};
void check(bool test,std::source_location p=std::source_location::current()) {
    if(!test)throw std::runtime_error("draft replay at "+std::to_string(p.line()));
}
void near(double a,double b,double eps=1e-9,std::source_location p=std::source_location::current()){
    if(std::abs(a-b)>eps)std::cerr<<"actual "<<a<<" expected "<<b<<'\n';
    check(std::abs(a-b)<=eps,p);
}
struct Builder {
    Style style;
    Scene s;
    void panel(Box b){
        unsigned id=unsigned(s.items.size()+1);
        if(style==Style::grid)gridBox(s,b,id,0);
        else meshBox(s,b,id,0);
    }
    void shaft(double x,double z,bool capped){
        panel({{x-t,1,z},{x+t,3,z+1}});
        panel({{x+1-t,0,z},{x+1+t,3,z+1}});
        for(double side:{z,z+1})panel({{x,0,side-t},{x+1,3,side+t}});
        if(capped)panel({{x,3-t,z},{x+1,3+t,z+1}});
    }
};
struct Route {
    Style style;
    double distance;
    double far() const{return 24+std::round(distance);}
    Panels flues(bool cap) const {
        Builder b{style,{}};
        b.shaft(24,12,cap);
        b.shaft(far(),12,false);
        return Air::panels(512,6,b.s);
    }
};
// Two half-metre donors on either side of the intake. Bound their
// entire possible outflows by all six faces and the global minimum
// donor mass before inferring the solver's relative pressure jump.
double intake(const Air &air,const Air::Flow &flow,double wind){
    Vec p{24,.25,12.25};
    for(auto d:{-.25,.25})check(air.support(p+ex*d).air==.5);
    auto faces=flow.faces();
    double q=0,area=0,limit=0;
    for(auto &f:faces) {
        if(f.axis==0 && f.centre==p) {area=f.area;q=f.rate;}
        if(length(f.centre-p)<.51)limit=std::max(limit,std::abs(f.rate));
    }
    check(area==.25 && 6*limit*dt<.55*(*std::min_element(flow.mass.begin(),flow.mass.end())));
    return (q-wind*area)*.5/(6*area);
}
void pressure(const Route &r){
    auto open=r.flues(false),closed=r.flues(true);
    Vec source{24.25,.25,12.25},remote{r.far()+.25,.25,12.25};
    auto p=Air::series();
    p.regionalPressure=0;
    p.forcing=Air::Forcing::prepared;
    Air cached(512,6);
    cached.burners()={FuelCharge{}.burner(source,1,.0005),FuelCharge{}.burner(remote,1,.0003)};
    auto full=cached;
    size_t retained=0,woken=0,saved=0;
    double shut=0,reopened=0,pJump=0;
    for(int k=0;k<60;++k){
        p.panels=k>=15 && k<30?closed:open;
        if(k==45)p.wind=-.5;
        auto ref=p;
        ref.regionalPressure.reset();
        ref.forcing=Air::Forcing::original;
        Air::Profile work;
        Air::Flow a,b;
        auto old=cached;
        cached.step(p,&work,&a);
        full.step(ref,nullptr,&b);
        check(a==b && cached.inventory()==full.inventory() && cached.exports()==full.exports());
        auto dp=intake(cached,a,p.wind);
        check(dp==intake(full,b,p.wind));
        if(k>=30 && k<45)pJump=std::max(pJump,std::abs(dp));
        if(k%10==9)check(cached.save()==full.save());
        check(work.seeded+work.retained+work.wakeups==work.patches);
        if(k==30) {
            check(old.pressureAt(source)!=cached.pressureAt(source));
            auto unedited=old;
            auto held=p;held.panels=closed;
            unedited.step(held);
            std::cout<<"strong distant refresh edited and unedited "
                     <<(old.pressureAt(remote)!=cached.pressureAt(remote))<<' '
                     <<(old.pressureAt(remote)!=unedited.pressureAt(remote))<<std::endl;
        }
        if(k==45)check(!work.retained && old.pressureAt(remote)!=cached.pressureAt(remote));
        retained+=work.retained;woken+=work.wakeups;saved+=work.pressureBudget-work.pressureRows;
        auto q=a.through(1,{{24,3,12},{25,3.01,13}});
        if(k>=15 && k<30)shut=std::max(shut,std::abs(q));
        if(k>=30 && k<45)reopened=std::max(reopened,q);
    }
    std::cout<<"regional retained wake rows saved, closed open "<<retained<<' '<<woken<<' '<<saved
             <<' '<<shut<<' '<<reopened<<" peak dp "<<pJump<<std::endl;
    check(retained && woken && saved && shut==0 && reopened>0 && pJump>0);

    // A weak far source lets us distinguish a genuinely local edit from
    // the global wind change. Compare each solve from the same gas state.
    Air test(512,6);
    test.burners()={FuelCharge{}.burner(remote,1,1e-8)};
    p.wind=0;p.regionalPressure=.0001;
    double maxError=0;
    for(int k=0;k<12;++k) {
        p.panels=k<4?closed:open;
        if(k==1)test.burners().push_back(FuelCharge{}.burner(source,1,1e-8));
        if(k==6)test.burners().front()=FuelCharge{}.burner(remote,1,.0005);
        if(k==9)p.wind=.5;
        auto prior=test,fresh=test;
        auto off=p;off.regionalPressure.reset();off.forcing=Air::Forcing::original;
        Air::Profile work;
        Air::Flow a,b;
        test.step(p,&work,&a);
        fresh.step(off,nullptr,&b);
        auto x=a.faces(),y=b.faces();
        check(x.size()==y.size());
        for(size_t j=0;j<x.size();++j){
            double error=std::abs(x[j].rate-y[j].rate);
            maxError=std::max(maxError,error);
            check(error<=24*x[j].area*(*p.regionalPressure)+1e-12);
        }
        if(k==4) {
            auto hold=prior;
            auto kept=p;kept.panels=closed;
            hold.step(kept);
            std::cout<<"far at reopen retained "<<work.retained<<" unchanged "
                     <<(prior.pressureAt(remote)==test.pressureAt(remote))<<" no edit unchanged "
                     <<(prior.pressureAt(remote)==hold.pressureAt(remote))<<std::endl;
            check(prior.pressureAt(remote) && work.retained &&
                  prior.pressureAt(remote)==hold.pressureAt(remote) &&
                  prior.pressureAt(remote)==test.pressureAt(remote));
        }
        if(k==9)check(!work.retained && prior.pressureAt(remote)!=test.pressureAt(remote));
    }
    std::cout<<"approx max m3/s "<<maxError<<std::endl;
    Air global(512,6);
    global.burners()={FuelCharge{}.burner(source,1,1e-7)};
    auto reuse=Air::series();reuse.reusePressure=.0001;
    int hits=0;
    for(int i=0;i<24;++i) {
        reuse.panels=i<12?closed:open;
        auto fullSolve=global;
        auto off=reuse;off.reusePressure=0;
        Air::Profile profile;
        Air::Flow a,b;
        global.step(reuse,&profile,&a);fullSolve.step(off,nullptr,&b);
        if(profile.pressureStep==Air::PressureStep::reused) {
            ++hits;
            auto x=a.faces(),y=b.faces();check(x.size()==y.size());
            for(size_t j=0;j<x.size();++j)
                check(std::abs(x[j].rate-y[j].rate)<=24*x[j].area*reuse.reusePressure+1e-12);
        } else check(a==b);
        if(i==12)check(profile.pressureStep==Air::PressureStep::topology);
    }
    std::cout<<"global hits "<<hits<<std::endl;
    check(hits);
}

void valley(const Route &r){
    Builder b{r.style,{}};
    b.panel({{24-t,0,10},{24+t,3,14}});
    auto wall=Air::panels(512,6,b.s);
    for(int halo:{2,4,8,12}) {
        ImplicitFlow f(512,6,halo);
        auto calls=allocation::calls;
        f.update(.75);
        for(double x=24;x<=r.far();x+=.25)check(f.velocity({x,.75,12.25})==ex*.75);
        check(!f.cells() && !f.regions() && calls==allocation::calls);
        auto w=f.update(.75,wall);
        auto speed=[&](double x,double z=12.25){return f.velocity({x,.75,z}).x;};
        near(speed(24),0);near(speed(r.far()),.75);
        check(speed(24.25)<.375 && speed(24,14.25)>.75);
        double residual=0;
        for(double x=16.25;x<32;x+=.5)for(double y=.25;y<6;y+=.5)
            for(double z=3.25;z<21;z+=.5) {
                Vec p{x,y,z};
                double net=0;
                for(auto d:{ex,ey,ez})net+=.25*dot(f.velocity(p+d*.25)-f.velocity(p-d*.25),d);
                residual=std::max(residual,std::abs(net));
            }
        check(residual<1e-9 && w.built==1);
        std::cout<<"halo cells centre 1m side residual "<<halo<<' '<<f.cells()<<' '
                 <<speed(24.25)<<' '<<speed(25)<<' '<<speed(24,14.25)<<' '<<residual<<std::endl;
        check(f.update(.75).retired==1 && !f.cells());
    }
}

template<class Flow> double mouth(const Flow &flow,double x,double z){
    double q=0;
    for(double i:{.25,.75})for(double j:{.25,.75})q+=flow.flux({x+i,3,z+j},1);
    return q;
}
void heat(const Route &r) {
    using M=ThermalFlow::Mode;
    Box bounds{{22,0,10},{27,5,15}};
    auto panels=r.flues(false);
    auto model=[&](M mode,double tol=0.){return ThermalFlow(512,6,bounds,mode,ThermalFlow::Boundary::open,tol);};
    auto fresh=model(M::fresh),cached=model(M::retained),basis=model(M::basis,.01);
    GasGrid grid(bounds,.5);
    auto retained=grid;
    GasGrid::Deposit fire[]={{{24.25,.25,12.25},{.0001,420}}};
    double input=0,out=0,peak=0,end=0,error=0,residual=0,net=0,accepted=0;
    double fullImbalance=0,heldImbalance=0;
    size_t hits=0,builds=0;
    for(int k=0;k<240;++k){
        auto source=std::span(fire).first(k<80?1:0);
        auto control=grid;
        auto a=fresh.advance(grid,dt,0,panels,source);
        auto b=cached.advance(retained,dt,0,panels,source);
        auto c=basis.advance(control,dt,0,panels,source);
        input+=source.empty()?0:fire[0].amount.joules;
        out+=a.transport.exported.joules;
        accepted+=b.transport.exported.joules;
        near(grid.inventory().joules+out,input,1e-6);
        near(retained.inventory().joules+accepted,input,1e-6);
        double q=mouth(fresh,24,12);
        near(q,mouth(cached,24,12));
        fullImbalance=std::max(fullImbalance,a.maxImbalance);
        heldImbalance=std::max(heldImbalance,b.maxImbalance);
        if(!k)near(q,0);
        peak=std::max(peak,q);end=q;
        error=std::max(error,std::abs(q-mouth(basis,24,12)));
        residual=std::max(residual,c.relativeResidual);
        net=std::max({net,a.maxImbalance,b.maxImbalance,c.maxImbalance});
        hits+=c.reusedPattern;
        builds+=b.builds;
    }
    std::cout<<"chimney peak end exports hits error residual imbalance "<<peak<<' '<<end<<' '
             <<out<<' '<<hits<<' '<<error<<' '<<residual<<' '<<net<<" fresh retained "
             <<fullImbalance<<' '<<heldImbalance<<std::endl;
    check(hits && builds==1 && peak>end && out>0 && error<.02 && residual<=.01000001 && net<1e-9);
}
// Keep the final metre at half-metre pitch. Only the downstream exterior
// lies in the path of the uncorrected wind. All other cuts are interior.
struct Journey {
    double peak{},arrival{},loss{};
    std::array<double,500> receipts{};
    size_t records{},bytes{},splits{},merges{},links{},peakAt{};
};
Journey town(const Route &r,bool compact) {
    Builder b{r.style,{}};
    for(double x:{4.,16.}) {
        for(double z:{7.,9.})b.panel({{x-1,0,z-t},{x+1,2.5,z+t}});
        b.panel({{x-1,2.5-t,7},{x+1,2.5+t,9}});
        for(double side:{x-1,x+1}){
            b.panel({{side-t,0,7},{side+t,.5,9}});
            b.panel({{side-t,1.5,7},{side+t,2.5,9}});
        }
    }
    auto panels=Air::panels(32,8,b.s);
    SharedAir::Policy p;
    p.adaptive=true;p.compact=p.persistent=compact;
    auto base=allocation::live;
    SharedAir a(32,8,{{},{24,8,16}},{{{23,0,0},{24,8,16}}},p);
    SharedAir::Deposit src[]={{{4.25,.75,8.25},{1,30}}};
    Journey result;
    double heat=0;
    for(int k=0;k<500;++k) {
        // No interior correction reaches the exterior cuts. With a
        // uniform donor the accepted fraction is speed * dt / pitch.
        auto before=a.inventory({{23.5,0,0},{24,8,16}});
        auto w=a.advance(dt,.75,k<360?panels:nullptr,std::span(src).first(k==0));
        near(w.exported.smoke,.75*dt*before.smoke/.5);
        near(w.exported.joules,.75*dt*before.joules/.5);
        result.loss+=w.exported.smoke;
        heat+=w.exported.joules;
        near(a.inventory().smoke+result.loss,1);
        near(a.inventory().joules+heat,30);
        auto received=a.inventory({{15,0,7},{17,2.5,9}});
        near(received.joules,30*received.smoke);
        result.receipts[k]=received.smoke;
        if(!result.arrival && received.smoke>.001)result.arrival=(k+1)*dt;
        if(k<360 && received.smoke>result.peak) {
            result.peak=received.smoke;
            result.peakAt=k+1;
            result.records=a.records();
            result.bytes=allocation::live-base;
        }
        if(k==240)check(a.operatorAt({4,.75,8}) && a.operatorAt({16,.75,8}) &&
                        !a.operatorAt({10,.75,8}));
        if(k==360)check(!w.cells && !w.regions && !a.operatorAt({4,.75,8}) && a.inventory().smoke>0);
        result.splits+=w.splits;result.merges+=w.merges;result.links+=w.direct;
    }
    std::cout<<"town compact arrival peak t mass records bytes per split merge direct exported "
             <<compact<<' '<<result.arrival<<' '<<dt*result.peakAt<<' '<<result.peak<<' '
             <<result.records<<' '<<result.bytes<<' '<<double(result.bytes)/result.records<<' '
             <<result.splits<<' '<<result.merges<<' '<<result.links<<' '<<result.loss<<std::endl;
    check(result.arrival && result.peak>.001 && result.loss>0 && result.splits && result.merges);
    return result;
}

void drift(const Route &r) {
    DriftAir a(512,4,{{},{512,4,4}});
    a.release({{24,.5,2},{24.5,1,2.5}},1);
    ImplicitFlow background(512,4);
    background.update(1);
    GasGrid donor({{0,.5,2},{512,1,2.5}},.5);
    donor.set({24.25,.75,2.25},{1,0});
    constexpr double step=.25;
    std::array<double,3> probes{88.,224.,r.far()};
    std::array<int,3> exact{},numerical{};
    double out=0,gridOut=0;
    for(int k=1;k<=1952;++k) {
        auto w=a.advance(step,1);
        gridOut+=donor.advance(background,step).exported.smoke;
        out+=w.exported().smoke;
        near(a.inventory().smoke+out,1);near(donor.inventory().smoke+gridOut,1);
        check(!a.numerical().records() && !w.numerical.cells);
        double centre=24.25+k*step;
        if(centre<=511.75) {
            near(a.moments().centreX,centre);
            near(a.moments().sigmaX,.5/std::sqrt(12.));
        }
        for(unsigned j=0;j<probes.size();++j) {
            auto x=probes[j];
            auto grams=a.inventory({{x,.5,2},{x+.5,1,2.5}}).smoke;
            near(grams,std::max(0.,1-2*std::abs(centre-x-.25)));
            if(grams>.001 && !exact[j])exact[j]=k;
            if(donor.at({x+.25,.75,2.25}).smoke>.001 && !numerical[j])numerical[j]=k;
            if(centre==x+.25) {
                double variance=0;
                for(double p=.25;p<512;p+=.5)
                    variance+=donor.at({p,.75,2.25}).smoke*(p-centre)*(p-centre);
                // Each tick moves a binomial half-share by 0.5 m.
                near(variance,k*.0625,1e-7);
                check(exact[j] && numerical[j] && numerical[j]<exact[j]);
                std::cout<<"probe distance drift donor sigma "<<x-24<<' '<<exact[j]*step<<' '
                         <<numerical[j]*step<<' '<<std::sqrt(variance+.25/12)<<std::endl;
            }
        }
        if(k==1951)near(out,.5);
    }
    near(out,1);check(!a.moving());
}

struct Movement {double peak{},arrival{},mass{},volume{},unknowns{};};
Movement move(const Route &r,R resolution) {
    SharedAir::Policy policy;
    policy.pitch=.5;policy.movement=resolution;policy.persistent=true;
    SharedAir air(32,6,{{},{32,6,6}},{},policy);
    Builder b{r.style,{}};
    b.shaft(4,2,false);
    auto panel=Air::panels(32,6,b.s);
    SharedAir::Deposit fire[]={{{4.25,.25,2.25},{.0001,420}}};
    double heat=0,out=0;
    Movement result;
    for(int k=0;k<640;++k) {
        auto w=air.advance(dt,.75,panel,std::span(fire).first(k<80));
        out+=w.exported.smoke;heat+=w.exported.joules;
        near(air.inventory().smoke+out,.0001*std::min(k+1,80));
        near(air.inventory().joules+heat,420*std::min(k+1,80),1e-6);
        auto q=mouth(air,4,2);
        // Open shaft with one inlet, one outlet and four impermeable sides.
        double incoming=0;
        for(double y:{.25,.75})for(double z:{2.25,2.75})incoming+=air.flux({4,y,z},0);
        near(incoming,q,1e-8);
        result.peak=std::max(result.peak,q);
        result.volume+=q*dt;
        result.unknowns+=w.unknowns/640.;
        double mass=air.inventory({{20,0,0},{24,6,6}}).smoke;
        if(!result.arrival && mass>1e-6)result.arrival=(k+1)*dt;
        result.mass=std::max(result.mass,mass);
    }
    std::cout<<"movement mode unknowns peak q volume arrival peak g "<<int(resolution)<<' '
             <<result.unknowns<<' '<<result.peak<<' '<<result.volume<<' '<<result.arrival<<' '
             <<result.mass<<std::endl;
    check(result.peak>0 && result.volume>0 && result.arrival);
    return result;
}
void transport(const Route &r) {
    auto a=town(r,false),b=town(r,true);
    check(a.receipts==b.receipts && a.loss==b.loss && b.links);
    drift(r);
    auto fine=move(r,R::fine);
    for(auto resolution:{R::metre,R::mixed,R::core})check(move(r,resolution).unknowns<fine.unknowns);
}
void trial(const char *name,Style style,const save::Bytes &bytes){
    Walker w;
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && t.uplands && t.uplands->fork() && t.uplands->crown);
    auto &c=*t.uplands->crown;
    auto from=c.point(c.pass);
    auto &fork=*t.uplands->fork();
    Vec to{fork.centerX(0),fork.bottom(0),formations::DryFork::z0};
    Route r{style,std::hypot(to.x-from.x,to.z-from.z)};
    check(r.distance>100 && r.distance<460);
    std::cout<<name<<" Crown "<<from.x<<' '<<from.y<<' '<<from.z<<" Fork "<<to.x<<' '
             <<to.y<<' '<<to.z<<" separation "<<r.distance<<std::endl;
    pressure(r);valley(r);heat(r);transport(r);
    check(t.checkpoint(w)==bytes);
}
}
int main(int argc,char **argv) try {
    std::cout<<std::setprecision(9);
    check(argc==1 || argc==3);
    if(argc==1) {
        Terrain t;
        Walker w;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(w,4);
        trial("fresh",Style::grid,t.checkpoint(w));
    } else {
        trial("grid",Style::grid,save::read(argv[1]));
        trial("mesh",Style::mesh,save::read(argv[2]));
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
