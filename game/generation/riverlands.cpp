#include "riverlands.hpp"

namespace spatial {
double Riverlands::terrain(const Sample &p,double x,double z,double original) const {
    using namespace geology_detail;
    // Preserve controls with their own accepted geometry, including the
    // chamber, the Red Basin formations and the western limestone gallery.
    auto outside=[](double r,double radius,double feather){return ramp(radius,radius+feather,r);};
    auto rect=[&](double cx,double cz,double a,double b,double feather) {
        return outside(std::max(std::abs(x-cx)-a,std::abs(z-cz)-b),0,feather);
    };
    double weight=std::min({
        rect(12,28,71,102,40),rect(-204,-16,28,32,30),
        outside(std::hypot(x+96,(z-656)*.71),101.,89.),rect(293,266,24,22,86),
        rect(-880,18,60,46,95),rect(-253,1268,17,17,52),
        // The west arches, old meander and its exposed banks.
        ramp(-1090.,-855.,x)+1-ramp(80.,292.,z)+ramp(1722.,1855.,z)
    });
    if(weight<=0)return original;
    weight=std::min(1.,weight);
    auto wave=noise(x,z,161,seed+150),grain=noise(x,z,41,seed+151);
    double chip=noise(x,z,9,seed+152);
    // A rainy west and a broad eastern lee. Blend the terrain processes,
    // never step the surface at a cartographic region boundary.
    double u=x+121*noise(x,z,564,seed+13)+46*noise(x,z,176,seed+14);
    double v=z+127*noise(x,z,504,seed+16)+41*noise(x,z,152,seed+17);
    double north=1-ramp(-1500.,-602.,v);
    double east=ramp(410.,1150.,u);
    double ridge=1-std::abs(noise(x+57*wave,z,176,seed+158));
    double mountain=77.+north*(81.+104*sq(ridge))+33*wave+11*grain+2*chip;
    double hills=69+21*wave+5*grain+.7*chip;
    double y=std::lerp(hills,mountain,north);
    y=std::lerp(y,original,(1-ramp(-1150.,-486.,x))*(.23+.77*north));
    double plains=37.+11*wave+3*grain+.6*chip+13*ramp(0.,1200.,-v);
    double dry=1-ramp(-1172.,-428.,v+.20*(u-1100.));
    double beds=69.+73*ramp(-.31,.25,wave+.17*grain)+17*wave+6*grain;
    double cliff=std::lerp(beds,7*std::round(beds/7.),.26)+1.25*chip;
    y=std::lerp(y,std::lerp(plains,cliff,dry),east);
    double wet=ramp(850.,1670.,v-.27*(u+1091))*(1-ramp(-1080.,0.,u));
    y=std::lerp(y,12.+3*wave+1.3*grain+.36*chip,wet);
    double lime=1-ramp(.25,1.24,sq((u+520.)/366.)+sq((v-710.)/446.));
    y+=lime*(17+39*sq(ridge)-31*(1-ramp(-.72,-.22,grain)));
    double level=stage(z);
    double valley=level+11.+wave*4.+grain*1.8+.5*chip;
    y=std::lerp(valley,y,ramp(38.,273.,p.bank()+24*grain));
    y=std::lerp(bed(p,z,grain+.43*chip),y,ramp(8.,60.,p.bank()));
    return std::lerp(original,y,weight);
}
} // namespace spatial
