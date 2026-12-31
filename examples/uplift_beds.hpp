#pragma once
#include "deposits.hpp"

namespace formations::atlas {
namespace uplift_detail {
using F=Facies;
// Successive geological events terminate against the erosion surface.
inline void cap(Column &c,double horizon,double surface,F f) {
    if(c.top()<surface)c.raise(std::min(surface,horizon),f);
}
inline double variation(unsigned seed,unsigned event) {
    return double(mix(seed+event)>>8)/8388608.-1.;
}
}

inline Column dome(double x,double z,unsigned seed) {
    using namespace uplift_detail;
    // Compression across strike produces an oblique elliptical outcrop.
    double radius=std::hypot((x+.21*z)/111.,(z-.21*x)/(70.+10*variation(seed,9)));
    double arch=(82.+6*variation(seed,10))*ramp(1.,0.,radius);
    double tilt=.032*x-.016*z;
    double bed=11.+arch+tilt+2.3*noise(x,z,37,seed+1);
    double erosion=78.-11.*radius+4*noise(x,z,26,seed+2)+1.8*noise(x,z,8,seed+3);
    // Beyond the outcrop, shallow cuestas follow resistant upper beds.
    double surface=std::min(erosion,bed+39.+9.*noise(x,z,36,seed+4)+2.*noise(x,z,6,seed+5));
    Column c;
    cap(c,bed,surface,F::granite);
    cap(c,bed+9,surface,F::shale);
    cap(c,bed+19,surface,F::sandstone);
    cap(c,bed+30,surface,F::limestone);
    cap(c,bed+36,surface,F::shale);
    cap(c,bed+51,surface,F::sandstone);
    return c;
}

inline Column graben(double x,double z,unsigned seed) {
    using namespace uplift_detail;
    // Four nearly parallel scarps separate two tilted horsts and a
    // sunken interior block. The dark bed follows every displacement.
    double u=x+3.5*noise(z,0,42,seed+20)+.025*z;
    double along=std::abs(z);
    double flex=3*noise(x,z,23,seed+21)+noise(x,z,7,seed+22);
    double base;
    bool basin=u>=-47 && u<42;
    if(basin) {
        double pass=z<0?14.*ramp(18.,0.,std::abs(x-10.)):0.;
        double ridge=ramp(35.,77.,along)*ramp(126.,82.,along);
        base=31.+(33.-pass)*ridge+.04*x+.42*flex;
    } else if(u>=-92 && u< -47)base=68.+.43*(u+65)+flex;
    else if(u>=42 && u<87)base=72.-.39*(u-60)+flex;
    else base=12.+.12*(128.-std::abs(x))+flex;
    Column c;
    c.raise(base,F::granite);
    c.raise(base+6,F::sandstone);
    c.raise(base+9,F::shale);
    c.raise(base+19+1.4*noise(x,z,13,seed+23),F::limestone);
    if(basin) {
        double fill=ramp(66.,31.,along)*std::max(0.,56.-c.top());
        c.raise(c.top()+fill*.32,F::gravel);
        c.raise(c.top()+fill*.68,F::silt);
    }
    return c;
}

inline Column island(double x,double z,unsigned seed) {
    using namespace uplift_detail;
    Column c;
    c.raise(10.+1.4*noise(x,z,32,seed+30),F::basalt);
    // Stagger the two vent histories. Later, shorter flows cap the
    // early submarine tongues. The two aprons overlap in the strait.
    for(unsigned k=0;k<26;++k)for(unsigned side:{0,1}) {
        if(side && (k<2 || k>23))continue;
        unsigned stream=seed+100+2*k+side;
        double dx=x-(side?62.:-58.)-3.*variation(stream,314);
        double dz=z-(side?8.:-3.)-5.*variation(stream,913);
        double run=std::hypot(dx+.16*dz,dz*.82);
        double end=91.-2.94*k+5.*variation(stream,200);
        double lobe=3.3*noise(x,z,24,stream)+1.4*noise(x,z,6,stream+500);
        double depth=(2.35-.009*run)*ramp(end+3.,end-12.,run+lobe);
        if(depth>0)c.raise(c.top()+depth,k%2?F::basalt:F::lava);
    }
    return c;
}

inline Column cone(double x,double z,unsigned seed) {
    using namespace uplift_detail;
    double dx=x-14.,r=std::hypot(dx,z);
    double old=14.+28.*ramp(57.,0.,std::hypot(x+40.,1.19*z))
              +2.*noise(x,z,29,seed+40)+.8*noise(x,z,6,seed+41);
    // Thin remnants of the older cone survive beneath the west flank.
    double radial=std::max(0.,1.-r/107.);
    double rise=std::max(0.,17.+86.*radial*radial-old);
    double angle=std::atan2(z,dx)+.055*noise(x,z,17,seed+42);
    double gully=ramp(8.,25.,r)*ramp(92.,46.,r)*
                 (13.*ramp(.65,1.,std::cos(11.*angle+.33))+
                   5.*ramp(.88,1.,std::cos(19.*angle-.9)));
    double ash=(3.+8.*ramp(134.,14.,r))*ramp(151.,107.,r);
    // A dry wash down the older flank cuts through the final ash
    // mantle and into the substrate. No ash survives inside the cut.
    double wash=13.*ramp(7.,1.,std::abs(z-1.2*noise(x,0,24,seed+43)))*
                ramp(-48.,-68.,x)*ramp(-119.,-102.,x);
    double summit=old+rise+ash;
    double surface=std::max(3.,summit-18.*ramp(14.,1.,r)-gully-wash);
    Column c;
    cap(c,old,surface,F::basalt);
    for(unsigned k=1;k<=12;++k) {
        double t=k/12.;
        double ripple=1.4*noise(x,z,21,seed+51+k);
        cap(c,old+rise*(t+t*(1.-t)*ripple*.09),surface,k%2?F::ash:F::lava);
    }
    cap(c,summit,surface,F::ash);
    return c;
}

inline Column springs(double x,double z,unsigned seed) {
    using namespace uplift_detail;
    double bed=45.-.233*x+2.5*noise(x,z,21,seed+63)+.7*noise(x,z,5,seed+64);
    Column c;
    c.raise(bed-7.,F::basalt);
    c.raise(bed,F::limestone);
    // Five independent lips on a sloping carbonate apron. Each sill
    // pinches the outlet to a notch and drops into the next pool.
    auto lip=[&](int i){return 90.-12.*i+2.6*variation(seed,80+i);};
    int i=std::clamp(int(std::floor((x+100.)/40.)),0,4);
    double u=x+100.-40.*i;
    double w=std::abs(z);
    double bank=9.*ramp(9.,19.+2.5*noise(x,z,21,seed+65),w);
    double rim=bank+.09*std::min(w,20.);
    double floor=lip(i)-5.+1.3*noise(x,z,8,seed+66);
    double upstream=(i?lip(i-1):102.);
    double y=std::lerp(upstream,floor,ramp(0.,7.,u));
    y=std::lerp(y,lip(i),ramp(31.,40.,u))+rim;
    double apron=ramp(-124.,-100.,x)*ramp(113.,100.,x)*
                 ramp(38.+3.*noise(x,z,13,seed+67),23.,w);
    c.raise(bed+apron*std::max(0.,y-bed),F::calcite);
    return c;
}
} // namespace formations::atlas
