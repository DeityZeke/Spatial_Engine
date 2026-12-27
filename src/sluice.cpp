#include "sluice.hpp"

namespace spatial {
namespace {
using records::valid;
constexpr double density=1000,gravity=9.81;
double square(double x) {return x*x;}

// Express the vertically integrated jet as an equivalent height at the
// bottom pressure difference. Below both surfaces the difference is
// constant. Above the lower surface the local speed falls as sqrt(H-z).
double wetHeight(double lift,double low,double head) {
    if(lift<=low) return lift;
    double depth=std::min(head,lift-low);
    double r=std::sqrt(1-depth/head);
    return low+2./3*depth*(1+r+r*r)/(1+r);
}
}
Sluice::Sluice(SluiceSetup setup,SluiceDrive drive,double lift)
    :basin(setup),input(drive),y(lift) {
    valid(basin.area>0);
    initialEnergy=energy();
    validate();
}
const Liquid &Sluice::water(unsigned i) const {
    valid(i<=1);
    return i?basin.right:basin.left;
}
double Sluice::level(unsigned i) const {
    return water(i).kg/(density*basin.area);
}
double Sluice::normal() const {
    auto thrustOnFace=[&](unsigned i) {return square(std::max(0.,level(i)-y));};
    return .5*gravity*density*basin.width*(thrustOnFace(0)-thrustOnFace(1));
}
double Sluice::thrust() const {
    return (input.counterKg-basin.bladeKg)*gravity+input.force;
}
double Sluice::rate() const {
    double h=level(0)-level(1);
    if(!y || std::abs(h)<=1e-12) return 0;
    double height=wetHeight(y,std::min(level(0),level(1)),std::abs(h));
    return density*basin.width*basin.coefficient*height*std::copysign(std::sqrt(2*gravity*std::abs(h)),h);
}
bool Sluice::held() const {
    return !v && ((y==input.stop && thrust()<=0) || (y==basin.travel && thrust()>=0) ||
                  std::abs(thrust())<=basin.grip*std::abs(normal()));
}
bool Sluice::resting() const {return held() && !rate();}
double Sluice::energy() const {
    double moving=basin.bladeKg+input.counterKg;
    double columns=.5*(level(0)*basin.left.kg+level(1)*basin.right.kg);
    return .5*moving*v*v+gravity*(columns+basin.bladeKg*y+input.counterKg*(basin.travel-y));
}
double Sluice::residual() const {
    return initialEnergy+account.externalJ-energy()-account.frictionJ-account.stopJ-account.headLossJ;
}
void Sluice::validate() const {
    valid(basin.width>=.001 && basin.width<=10 && basin.travel>=.001 && basin.travel<=basin.height &&
          basin.height<=10 && basin.area>=.01 && basin.area<=100 &&
          basin.bladeKg>=.1 && basin.bladeKg<=10000 &&
          basin.grip>=basin.slide && basin.slide>=0 && basin.grip<=2 &&
          basin.coefficient>0 && basin.coefficient<=1);
    for(auto &b:{basin.left,basin.right}) {
        b.validate();
        valid(b.kg<=density*basin.height*basin.area);
    }
    valid(input.counterKg>=.1 && input.counterKg<=10000 && std::abs(input.force)<=100000 &&
          input.stop>=0 && input.stop<basin.travel && input.stop<=y && y<=basin.travel &&
          (y!=input.stop || v>=0) && (y!=basin.travel || v<=0));
    valid(time>=0 && time+1./60>time && initialEnergy>=0 && account.frictionJ>=0 &&
          account.stopJ>=0 && account.headLossJ>=0 && account.grossKg>=std::abs(account.signedKg) &&
          std::isfinite(account.grossKg+initialEnergy+std::abs(account.externalJ)) &&
          std::abs(residual())<1e-8*(1+initialEnergy+std::abs(account.externalJ)));
}
void Sluice::configure(SluiceDrive drive) {
    auto next=*this;
    next.input=drive;
    next.account.externalJ+=(drive.counterKg-input.counterKg)*(.5*v*v+gravity*(basin.travel-y));
    next.validate();
    *this=next;
}
void Sluice::swap() {std::swap(basin.left,basin.right);}

double Sluice::transfer(double meanLift,double dt) {
    double a=level(0),b=level(1),head=std::abs(a-b);
    if(!meanLift || head<=1e-12) return 0;
    double low=std::min(a,b);
    double area=basin.width*basin.coefficient*wetHeight(meanLift,low,head);
    // Integrate falling head to equilibrium. The exposure correction is
    // frozen during this interval when the aperture is partly submerged.
    double kg=density*hydraulicVolume(head,2/basin.area,area,gravity,dt);
    auto &from=a>b?basin.left:basin.right;
    auto &to=a>b?basin.right:basin.left;
    kg=std::min(kg,.5*(from.kg-to.kg));
    if(from.kg-kg==from.kg || to.kg+kg==to.kg) return 0;
    to.add(from.take(kg));
    double signedKg=std::copysign(kg,a-b);
    account.headLossJ+=gravity*kg*(head-kg/(density*basin.area));
    account.signedKg+=signedKg;
    account.grossKg+=kg;
    return signedKg;
}

void Sluice::move(double left,SluiceStep &step) {
    const double mass=basin.bladeKg+input.counterKg,drive=thrust();
    while(left>0) {
        valid(++step.intervals<=1024);
        if(held()) {
            if((y==input.stop && drive<0) || (y==basin.travel && drive>0))
                step.stopImpulse-=drive*left;
            step.signedKg+=transfer(y,left);
            return;
        }
        // Hold guide load until the next coupling sample, stop or change
        // of direction. Split reversals so friction always opposes travel.
        double sign=std::copysign(1.,v?v:drive);
        double drag=basin.slide*std::abs(normal());
        double acc=(sign*drive-drag)/mass,speed=std::abs(v);
        double bound=sign>0?basin.travel:input.stop;
        double h=left;
        bool halt=acc<0 && speed+acc*h<=0;
        if(halt) h=-speed/acc;
        double gap=std::abs(bound-y);
        bool hit=(speed+.5*acc*h)*h>=gap;
        if(hit) {
            double arrival=std::sqrt(std::max(0.,speed*speed+2*acc*gap));
            h=std::min(h,2*gap/(speed+arrival));
        }
        valid(h>0);
        double mean=y+sign*h*(.5*speed+acc*h/6);
        double end=y+sign*h*(speed+.5*acc*h);
        if(hit || (sign>0?end>=bound:end<=bound)) {hit=true;end=bound;}
        account.externalJ+=input.force*(end-y);
        account.frictionJ+=drag*std::abs(end-y);
        step.signedKg+=transfer(mean,h);
        y=end;
        v=sign*(speed+acc*h);
        if(hit) {
            account.stopJ+=.5*mass*v*v;
            step.stopImpulse-=mass*v;
            ++step.impacts;
        }
        if(hit || halt) v=0;
        left-=h;
    }
}
SluiceStep Sluice::advance(double dt) {
    valid(dt>=1e-9 && dt<=1 && time+dt>time && time+dt+1./60>time+dt);
    SluiceStep step;
    if(resting()) {
        step.retained=true;
        if((y==input.stop && thrust()<0) || (y==basin.travel && thrust()>0))
            step.stopImpulse=-thrust()*dt;
        time+=dt;
        return step;
    }
    auto next=*this;
    int count=int(std::ceil(dt*240));
    for(int i=0;i<count;++i) next.move(dt/count,step);
    next.time+=dt;
    next.validate();
    *this=next;
    return step;
}

save::Bytes Sluice::checkpoint() const {
    records::Writer w;
    w.put(0x31434c53); // SLC1
    for(double x:{basin.left.kg,basin.left.joules,basin.right.kg,basin.right.joules,
                  basin.bladeKg,basin.width,basin.travel,basin.area,basin.height,
                  basin.grip,basin.slide,basin.coefficient,input.counterKg,input.force,
                  input.stop,y,v,time,initialEnergy,account.externalJ,account.frictionJ,
                  account.stopJ,account.headLossJ,account.signedKg,account.grossKg}) w.real(x);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
Sluice Sluice::restore(records::View data) {
    valid(data.size()>=4 && records::Reader{data.last(4)}.get()==records::checksum(data.first(data.size()-4)));
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x31434c53);
    SluiceSetup setup{{r.real(),r.real()},{r.real(),r.real()},r.real(),r.real(),r.real(),
                      r.real(),r.real(),r.real(),r.real(),r.real()};
    SluiceDrive drive{r.real(),r.real(),r.real()};
    Sluice result(setup,drive,r.real());
    result.v=r.real();
    result.time=r.real();
    result.initialEnergy=r.real();
    result.account={r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    valid(r.rest.empty());
    result.validate();
    return result;
}
} // namespace spatial
