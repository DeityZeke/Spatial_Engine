#include "landforms.hpp"
#include "geology_noise.hpp"

namespace formations {
using namespace spatial::geology_detail;
using spatial::Rock;
using spatial::records::valid;
namespace {
using L=Landscape;
struct Surface {
    double h;
    Rock rock;
    L::Province province;
    void blend(double w,double y,Rock r,L::Province p) {
        h=std::lerp(h,y,w);
        if(w>=.5){rock=r;province=p;}
    }
};

// Each province works in local coordinates bent by the same regional
// structure. The shorter wavelength is only used at an exposed edge.
struct Site {
    double x,z,warp,grain,chip;
    unsigned seed;
    double pick(unsigned k) const {return double(mix(k+seed)>>8)/8388608.-1;}
};
double positive(double x){return std::max(0.,x);}
double ridge(double x){return positive(1.-std::abs(x));}

// The dry channel below Dry Fork swings through a terrace. Old levees
// enclose a backswamp, interrupted by a younger breach and a splay.
// The channel and the raised bar use a common tangent, including in bends.
void meadows(Surface &s,const Site &p) {
    auto [x,z,warp,grain,chip,seed]=p;
    double v=z-1510.;
    double axis=940.+34.*std::sin(.022*v)+13*noise(0,z,120,seed+171);
    double u=x-axis,d=std::abs(u);
    double valley=ramp(155.,78.,std::abs(x-973.+21*warp))+
                  1.20*ramp(264.,134.,std::abs(x-1090.+41*warp))*ramp(1500.,1640.,z);
    double weight=ramp(1220.,1360.,z)*std::min(1.,valley);
    if(!weight)return;
    double plain=84.-.027*v,step=ramp(56.,70.,d+grain*4);
    double riser=7.*step+2.9*ramp(89.,123.,d+6*warp);
    double h=plain+riser+(.63*grain+.31*chip+warp)*(.33+2.2*step);
    Rock cover=Rock::soil;
    if(d<76.) {
        // Single-entrance remnant channels in a lower backswamp.
        double back=ramp(27.,44.,d)*ramp(76.,56.,d)*ramp(150.,86.,std::abs(v));
        double ford=ramp(27.,8.,std::abs(v-57.-.42*u));
        double levee=ramp(9.,15.,d)*ramp(28.,18.,d)*(1.-ford*(u>0));
        double bed=ramp(17.,8.,d),bar=ramp(1.,.1,sq((v-121.)/53.)+sq((u+.6)/6.8));
        h+=1.95*levee-3.6*bed+4.5*bar-1.7*back;
        if(bed>.2 || bar>.04)cover=bar>.12?Rock::gravel:Rock::sand;
        else if(back>.34)cover=Rock::clay;
        if(u>11.) {
            double lobe=ramp(11.,19.,u)*ramp(67.,31.,u)*
                        ramp(1.,.18,std::abs(v-57.-.42*u)/(6.+.36*u));
            h+=2.7*lobe;
            if(lobe>.15)cover=Rock::sand;
        }
    }
    // Cut off the older horseshoe without closing its throat into a
    // complete ring. Different end plugs leave different exit heights.
    double a=(x-1012.+4.*warp)/48.,b=(z-1604.)/66.;
    double remnant=ramp(.33,.12,std::abs(std::hypot(a,b)-1.))*
                    ramp(-.93,-.58,a);
    h=std::lerp(h,plain-2.1+.62*b+grain*.27,remnant);
    if(remnant>.4)cover=Rock::clay;
    // Shallow mineral pools on the meadow, including a closed lip.
    for(int n=0;n<3;++n) {
        double r=sq((x-1120.-57*n-10*p.pick(91+n))/(26.+8*p.pick(129+n)))+
                 sq((z-1700.-44*p.pick(94+n))/(20.+4*p.pick(133+n)))+.13*chip;
        if(r<2.) {
            h=std::lerp(h,plain+8.+1.68*ramp(.23,1.,r)+.23*grain,ramp(2.,.89,r));
            if(r<.75)cover=Rock::clay;
        }
    }
    s.blend(weight,h,cover,L::meadows);
}

// Cross-troughs from the east end above a deeper glacial floor.
// The last 30 m of the lower branch follow a resistant hanging lip.
void icePass(Surface &s,const Site &p) {
    auto [x,z,warp,grain,chip,seed]=p;
    double a=x-964.-19*noise(0,z,162,seed+41),v=z-628.;
    double w=ramp(249.,148.,std::hypot(a-45.,v*1.12)+17*warp+7*grain);
    if(!w)return;
    double axis=v-18*noise(x,0,92,seed+42)-.20*a;
    double beside=std::abs(axis),width=22.+9*ramp(68.,143.,a);
    double apron=ramp(31.,121.,std::abs(a)+18*grain+13*warp);
    double floor=124.-v*.095,side=ramp(12.,57.,a);
    double bed=floor+47.*side+.12*positive(a-35.);
    double h=floor+apron*(108.+31*warp+21.*grain+9*chip)+.7*grain;
    // Glacial polish. The downstream end is shorter and more broken.
    double u=(z-579.)/55.,lateral=(a+13.)/23.;
    double hump=positive(1.-sq(lateral)-sq(u*(u>0?2.1:.85)));
    h+=hump*(12.+.7*std::sin(16.*lateral));
    double slot=ramp(width+32.,width-11.,beside+3*grain)*ramp(15.,48.,a)*ramp(205.,148.,a);
    h=std::lerp(h,bed+.018*sq(beside)+1.5*grain,slot);
    // A narrow incision crosses the hanging lip and ends in a rock
    // bowl just beyond the drop. The broader trough continues south.
    double gorge=ramp(18.,6.,beside)*ramp(-16.,7.,a)*ramp(158.,104.,a);
    double sill=floor+45*ramp(24.,35.,a)+.12*positive(a-35.);
    double plunge=ramp(1.,0.,sq((a-11.)/19.)+sq(axis/17.));
    h=std::lerp(h,sill,gorge)-7.*plunge;
    Rock rock=apron>.26 || hump>.04 || gorge>.27?Rock::granite:Rock::soil;
    if(slot>.8 && beside>11.)rock=Rock::gravel;
    s.blend(w,h,rock,L::icefield);
}

// Carbonate pavement. Two joint sets widen into unequal grikes.
// Adjacent collapses on the same belt coalesce into a fine-filled floor.
void chalk(Surface &s,const Site &p,const LandformBlueprint &b) {
    auto [x,z,warp,grain,chip,seed]=p;
    double v=z-1070.,u=x-1312.-.12*v-14*warp;
    double w=ramp(125.,71.,std::hypot(u,.43*v)+8*grain+2*chip);
    if(!w)return;
    auto joint=[](double q,double pitch){return ramp(6.3,1.,std::abs(std::remainder(q,pitch)));};
    double cross=joint(v-.39*u+2*grain+13*warp,b.jointSpacing*.69);
    double crack=std::max(joint(u+b.strike*v+grain,b.jointSpacing),cross*ramp(-.7,.08,grain));
    double upland=153.-.046*v+9.*warp+2.*grain+.73*chip;
    double h=upland-(6.2+2.1*warp)*crack;
    double hollow=0.;
    for(int i=0;i<4;++i) {
        double r=sq((u+18*std::sin(i*2.)+9*p.pick(62+i))/(29.+7*p.pick(69+i)))+
                 sq((v+62.-42.*i)/(40.+8*p.pick(78+i)));
        hollow=std::max(hollow,ramp(1.35,.34,r+.15*grain));
    }
    h=std::lerp(h,119.+grain*.4+warp,hollow);
    Rock cover=hollow>.85?Rock::clay:crack>.9?Rock::gravel:
               grain+.38*chip>.35?Rock::soil:Rock::limestone;
    s.blend(w,h,cover,L::pavement);
}

// Nested volcanic field. Exposures use existing intrusive rock and
// fragmental cover as proxies. No new mineral, melt or buried layer.
void volcanic(Surface &s,const Site &p,const LandformBlueprint &b) {
    auto [x,z,warp,grain,chip,seed]=p;
    double u=x-1480.-25*p.pick(200),v=z-680.-21*p.pick(201);
    double w=ramp(323.,223.,std::hypot(u,v*.90)+21*warp+7*grain);
    if(!w)return;
    double phi=std::atan2(v,u);
    double rho=std::hypot(u+.19*v,v*1.08);
    double r=rho+8*grain+4*chip+(10*std::sin(3*phi)+4*std::sin(7*phi+grain))*ramp(0.,70.,rho);
    double floor=145.-.06*v+8*warp+3*grain;
    // A resistant caldera rim is cut by radial gullies and one deep
    // breach, still higher than the collapsed floor.
    double breach=ramp(66.,16.,std::abs(u-.37*v))*ramp(22.,57.,v);
    double line=std::sin(11.*phi+2.8*warp+grain)+.37*std::sin(7.*phi+grain);
    double cut=22.*ridge(2.3*line)*ramp(81.,142.,r)*ramp(262.,199.,r);
    double outer=positive(1.-positive(r-87.)/171.);
    double rim=b.calderaRise*outer*outer*(1.-.34*breach+.15*warp+.08*std::sin(5.*phi))+
               6*chip+4*grain-cut;
    double inside=33.+grain*2.+chip;
    double flank=std::lerp(inside,rim,ramp(54.,83.,r));
    // Younger dome with an angular apron inside the collapsed block.
    double dome=std::hypot(u+22.,(v+3.)*.86);
    double h=floor+flank+17.*ramp(40.,14.,dome)+41.*ramp(26.,4.,dome+3*chip);
    Rock rock=dome<22. || (r>60. && r<108.+21*chip+15*grain)?Rock::granite:Rock::gravel;
    if(flank<11. && grain>.11)rock=Rock::soil;
    // Eroded flank plug and dyke exposed along the same fracture.
    double d=u+142.+v*.36,neck=std::hypot(d,v*.78-21.);
    double plug=89*ramp(18.,9.,neck+2*chip)+19*ramp(41.,5.,neck);
    double dyke=19*ramp(9.,3.,std::abs(d+2*grain))*ramp(83.,22.,std::abs(v-28.));
    if(plug+dyke>1.){h+=std::max(plug,dyke);rock=Rock::granite;}
    // Successive lobes run out of the same breach. The channel banks
    // survive across the front of the older lobe. Pressure ridges
    // curve around each advancing toe, away from the channel floor.
    if(v>80.)for(int i=0;i<2;++i) {
        double a=u-.37*v+(i?19.:-12.)-8.*std::sin(.031*v)-6*grain;
        double end=i?182.:225.;
        double t=(v-82.)/(end-82.),half=22.+12*t+3*warp;
        double q=std::hypot(a/half,positive(v-end+31.)/31.);
        double lobe=ramp(1.14,.82,q)*ramp(0.,.27,t);
        if(!lobe)continue;
        double bank=ramp(9.,3.,std::abs(std::abs(a)-10.));
        double channel=ramp(10.,3.,std::abs(a))*ramp(1.,.64,t);
        double buckles=ramp(.25,.81,t)*std::sin(.42*(v+.014*a*a));
        h+=lobe*(11.+4*bank-5*channel+2*buckles+2*chip);
        if(lobe>.27)rock=Rock::granite;
    }
    // A granular cone with an inset crater beside a lower, wider maar.
    double cu=u-153.+4*chip,cv=(v-70.)*.92+4*grain;
    double cone=std::hypot(cu,cv);
    if(cone<92.) {
        double angle=std::atan2(cv,cu);
        double ravine=std::sin(7*angle+.6*grain)+.43*std::cos(11*angle);
        double vent=std::hypot(cu-4.,cv+2.);
        double flank=75*positive(1.-std::abs(cone-24.)/67.)+5*chip+8*grain;
        flank-=ramp(16.,44.,vent)*(11*ridge(2*ravine)+19*ramp(-7.,12.,cu)*ramp(16.,3.,std::abs(cv)));
        double lip=std::lerp(20.,flank,ramp(9.,23.,vent));
        h=std::lerp(h,floor+18.+lip,ramp(92.,57.,cone));
        rock=Rock::gravel;
    }
    double ring=std::hypot((u+90.)*.93+3*grain,v-159.+2*chip);
    if(ring<69.) {
        h+=11.*ridge((ring-47.)/22.)-30.*ramp(46.,20.,ring);
        rock=ring<24.?Rock::clay:Rock::gravel;
    }
    s.blend(w,h,rock,L::caldera);
}

// The sandstone table breaks up into resistant ribs at the edge.
// Slot channels cross the table and spread into adjoining fans below.
void tableland(Surface &s,const Site &p,const LandformBlueprint &b) {
    auto [x,z,warp,grain,chip,seed]=p;
    double v=z-1220.,u=x-1556.-14*warp;
    double w=ramp(290.,199.,std::hypot(u,.33*v)+13*grain+4*chip)*
             ramp(-413.,-262.,v+16*warp)*ramp(363.,269.,v+10*warp);
    if(!w)return;
    double strike=b.strike+.14*p.pick(300);
    double reach=v+strike*u;
    double dx=u-strike*v;
    double foot=reach+18*grain+10*chip+23.*std::sin(.043*dx);
    double fault=ramp(86.,99.,dx+5*grain);
    double lift=b.relief+42.*fault+22.*ramp(-68.,-83.,dx)+.067*u;
    double high=ramp(57.,-80.,foot);
    double cap=ramp(6.,-7.,foot)*.49+ramp(28.,9.,foot)*.23+high*.28;
    double floor=90.-.043*reach;
    double h=floor+lift*cap+5.+high*(15*warp+5*grain+1.8*chip);
    Rock rock=cap>.47?Rock::sandstone:Rock::gravel;
    // Closely spaced exposed joints on the footwall. Their intersections
    // isolate necks, and the resistant caps retreat in steps.
    double j1=std::abs(std::remainder(dx+4*grain,b.jointSpacing));
    double j2=std::abs(std::remainder(reach+.2*dx+5*chip,b.jointSpacing*1.21));
    double crack=ramp(8.,1.,std::min(j1,j2))*ramp(-153.,-44.,reach+11*grain);
    h-=high*crack*(38.+21*warp);
    if(crack>.57 && high>.55)rock=Rock::shale;
    if(reach>-30. && reach<173.) {
        // A retreating line of remnants below the cliff front. Unequal
        // caps, split stems and basal flares are actual station relief.
        // Include neighbours so that a leaning shoulder can cross its
        // placement interval without a discontinuity.
        int middle=int(std::round(dx/b.jointSpacing));
        int margin=b.jointSpacing<36.?2:1;
        for(int cell=middle-margin;cell<=middle+margin;++cell) {
            unsigned key=hash(cell,0,seed+302);
            double cx=dx-cell*b.jointSpacing+7*p.pick(key);
            double cz=reach-70.-38*p.pick(key+1);
            double height=66.+32.*p.pick(key+2);
            double slope=.36*p.pick(key+3);
            double thick=1.+.22*p.pick(key+4);
            double a=(cx+slope*cz)/thick,bz=cz*(1.+.37*p.pick(key+5));
            double r=std::max({std::abs(a),std::abs(bz),.71*std::abs(a+bz),.82*std::abs(a-bz)})+2.*chip;
            double apron=17.*ramp(30.,10.,r)+11.*ramp(16.,9.,r);
            double stem=(height-19.)*ramp(13.,7.,r);
            double cap=13.*ramp(8.,5.,r)*(1.+.28*chip);
            double spur=std::hypot((a-13.)*.88,bz-4.+3*grain);
            double tower=std::max(stem+cap,(28.+22*p.pick(key+6))*ramp(13.,5.,spur));
            if(floor+apron+tower>h) {
                h=floor+apron+tower;
                rock=cap>3.?Rock::sandstone:tower>8.?Rock::shale:Rock::gravel;
            }
        }
    }
    // Playa with a nearly level fine bed and an exposed gravel margin.
    double radius=std::hypot((u+8*grain)/145.,(reach-205.)/84.);
    h=std::lerp(h,73.+.49*radius+.19*grain+.1*chip,ramp(1.24,.64,radius));
    if(radius<.81)rock=Rock::clay;
    for(int n=-1;n<=1;++n) {
        double a=dx-104.*n-(17.+6*p.pick(305+n))*std::sin(.029*reach+n)+4*grain;
        double d=std::abs(a),fan=ramp(7.,38.,reach)*ramp(168.,46.,reach);
        if(d>100.)continue;
        if(reach<71.) {
            // Narrow inset bed. The slot gives way to a wider outlet
            // through the stepped escarpment at the fan apex.
            double span=9.+3*warp+.32*positive(reach+7.);
            double valley=ramp(3.4*span,span,d)*ramp(-338.,-180.,reach);
            double slot=ramp(span,.3*span,d);
            double y=floor+positive(51.-reach)*.16+15.+(1.-slot)*.44*lift;
            h=std::lerp(h,std::min(h,y),valley*(.94+.06*slot));
            if(slot>.67 && valley>.48)rock=Rock::gravel;
        }
        if(fan>0.) {
            double width=9.+.43*reach;
            double lobe=fan*ramp(1.,.16,d/width);
            double branches=ramp(6.,1.,std::abs(d-.23*reach));
            h+=lobe*(18.-5.*branches+2.*grain);
            if(lobe>.06)rock=reach<87.?Rock::gravel:Rock::sand;
        }
    }
    // Resistant rock left isolated on the stripped pediment.
    double outlier=std::hypot(u-162.+6*grain,(reach-184.)*.69)+5*grain+3*chip;
    if(outlier<48.) {
        h+=28.*ramp(48.,15.,outlier)+34.*ramp(31.,22.,outlier)+36.*ramp(21.,12.,outlier);
        rock=outlier<28.?Rock::granite:Rock::gravel;
    }
    s.blend(w,h,rock,radius<1.13?L::playa:L::rift);
}

// Transport from west to east. Longitudinal crests splay at the foot
// of the outlier. A star forms at the convergence of several crests.
void sandSea(Surface &s,const Site &p) {
    auto [x,z,warp,grain,chip,seed]=p;
    double u=x-1552.,v=z-1640.-18.*warp;
    double w=ramp(301.,187.,std::hypot(u+.14*v,1.46*v)+18*grain+9*chip);
    if(!w)return;
    double apron=95.-.036*v+.021*u+warp*2.1+.6*grain;
    double crest=0.;
    for(int i=-2;i<=2;++i) {
        double along=u+32*p.pick(409+i);
        double axis=v-(45.+2*p.pick(418+i))*i-.096*along-9*std::sin(along*.025+i)+3*grain;
        double lip=ridge(axis/(axis>0?14.:26.))*ramp(236.,100.,std::abs(along));
        crest=std::max(crest,lip*(16.+6*p.pick(421+i)));
    }
    double hollow=ramp(1.,.2,sq((u+79.)/41.)+sq((v+32.)/15.));
    double xstar=u-98.,zstar=v+28.;
    double star=0.;
    for(int n=0;n<5;++n) {
        double a=n*1.2566370614+.21*p.pick(490+n);
        double q=xstar*std::cos(a)+zstar*std::sin(a);
        double d=zstar*std::cos(a)-xstar*std::sin(a)+.0025*q*q;
        double arm=37.*ridge(q/106.)*ridge(d/(d>0?28.:42.))*ramp(-31.,0.,q);
        star=std::max(star,arm);
    }
    double h=apron+std::max(star,crest)-6*hollow;
    Rock rock=hollow>.4?Rock::clay:crest+star>2. || grain>-.20?Rock::sand:Rock::gravel;
    // A blowout at the anchored margin leaves two trailing arms.
    double a=u+140.,b=v-65.;
    double deflation=ramp(1.,.19,sq(a/68.)+sq(b/44.));
    double nose=ramp(35.,12.,std::abs(b))*ramp(68.,0.,std::abs(a-39.+.074*b*b));
    if(deflation+nose>0.) {
        h=std::lerp(h,apron-5*deflation+22.*nose,std::min(1.,deflation+nose));
        rock=deflation>.6 && nose<.3?Rock::soil:Rock::sand;
    }
    s.blend(w,h,rock,L::dunes);
}

// A former coast on some seeds. A reference contour follows the
// exposed shelf to the old eastern survey edge. No water is created.
void shore(Surface &s,const Site &p) {
    auto [x,z,warp,grain,chip,seed]=p;
    double edge=ramp(1254.,1360.,x+14*warp)*ramp(904.,1024.,z+12*grain)*
                ramp(1880.,1750.,z+23*warp+14*grain);
    if(!edge)return;
    double rock=ramp(1388.,1248.,z+26*warp);
    double cape=64.*std::sin(.028*(z-994.)+.4*warp)+26.*std::cos(.046*z+grain);
    double d=x-1440.-rock*cape-19*warp-11*grain;
    double terrace=ramp(0.,-13.,d+3*chip),cliff=ramp(-18.,-33.,d+6*grain);
    double beach=ramp(28.,-46.,d),berm=ridge((d+12.)/13.);
    double shelf=ramp(38.,127.,d);
    double offshore=x-1669.-15*warp;
    double drop=ramp(25.,111.,offshore);
    // A narrow submarine canyon crosses the break at the estuary.
    double canyon=ramp(43.,5.,std::abs(z-1360.-.26*offshore+17*grain));
    double h=LandformBlueprint::highstand-6.-11.*shelf-27.*drop+
             std::lerp(11*beach+3*berm,13*terrace+54*cliff,rock)+
             2*warp+.62*grain+.32*chip-16*canyon*ramp(-74.,29.,offshore);
    h+=cliff*rock*(19*warp+9*grain+6*chip);
    Rock cover=d>35.?Rock::gravel:rock>.36?Rock::sandstone:d> -48.?Rock::sand:Rock::soil;
    L::Province district=d>35.?L::playa:rock>.36?L::rift:L::dunes;
    // Widen the outer end of a sheltered inlet. Raised shoulders
    // retain the cliff's upper surface on both sides.
    double inlet=std::abs(z-1160.-18*std::sin(.036*x)-6*grain);
    double ria=ramp(1300.,1410.,x)*ramp(75.,22.,inlet-.20*(x-1390.));
    double branch=std::abs(z-1150.-.63*(1440.-x)+7*grain);
    ria=std::max(ria,ramp(1308.,1368.,x)*ramp(1452.,1412.,x)*ramp(29.,8.,branch));
    h=std::lerp(h,std::min(h,82.-.053*(x-1390.)+.0032*sq(std::min(inlet,branch))),ria);
    if(ria>.5){cover=Rock::clay;district=L::playa;}
    // A narrower bedrock neck connects the point to the mainland.
    double neck=ramp(1336.,1416.,x)*ramp(1572.,1544.,x)*
                ramp(19.,8.,std::abs(z-1236.-6*grain-.10*(x-1460.)));
    double point=ramp(1.26,.53,sq((x-1544.)/47.)+sq((z-1244.)/28.)+.19*chip);
    if(neck+point>0.) {
        h=std::max(h,std::lerp(h,101.+4*grain+27*point,std::max(neck,point)));
        if(neck+point>.4){cover=Rock::sandstone;district=L::rift;}
    }
    // Aligned high stacks and low stumps. More distant summits
    // share one low ridge below the comparison contour.
    double backbone=x-1640.-36*std::sin(.018*z)-9*warp;
    h+=11*ramp(68.,6.,std::abs(backbone))*ramp(214.,119.,std::abs(z-1180.));
    for(int k=0;k<6;++k) {
        double a=backbone-17*p.pick(510+k),b=z-1042.-54.*k-9*p.pick(525+k);
        double r=std::max({std::abs(a),std::abs(b),std::abs(.72*a-.49*b)})+2*chip;
        if(r>24.)continue;
        double rise=11*ramp(24.,11.,r)+(k%3==0?9.:47.+18*p.pick(545+k))*ramp(17.,6.,r);
        h+=rise;
        if(rise>7.){cover=Rock::sandstone;district=L::rift;}
    }
    // A distributary fan advances from the meadow into the shelf.
    // Split the trunk, then incise across the individual sandy lobes.
    double channel=z-1405.-11*std::sin(.042*x)-6*grain;
    double width=45.+.45*positive(x-1332.);
    double fan=ramp(1.19,.68,std::abs(channel)/width)*ramp(1664.,1524.,x+15*grain+6*chip);
    if(fan) {
        double sediment=94.1-.008*(x-1350.)+.8*warp+.4*grain;
        double distance=1.e6,lobes=0.;
        for(int k=-1;k<=1;++k) {
            double a=std::abs(channel-k*.36*positive(x-1408.)-k*5*warp);
            distance=std::min(distance,a);
            lobes=std::max(lobes,ramp(1.,.34,sq((x-1532.-15*p.pick(570+k))/86.)+sq(a/48.)));
        }
        double bank=1.82*ridge((distance-13.)/8.);
        double groove=ramp(12.,4.,distance);
        sediment+=2*lobes+bank-6.5*groove-2.2*ramp(22.,48.,distance);
        h=std::lerp(h,sediment,fan);
        if(fan>.31) {
            cover=distance<16. || lobes>.7?Rock::sand:Rock::clay;
            district=L::meadows;
        }
    }
    // A recurved spit reaches down-coast. Beyond the gap a detached
    // barrier encloses the shallows, cut by two smaller tidal creeks.
    if(z>1460.) {
        double flat=ramp(1480.,1570.,z)*ramp(35.,83.,d)*ramp(165.,108.,d);
        double finger=std::abs(z-1673.-14*grain-.21*d);
        double creek=std::min(finger,std::abs(finger-.38*positive(130.-d)));
        h=std::lerp(h,91.3+1.6*warp+.6*grain-3.4*ramp(13.,3.,creek),flat);
        if(flat>.56){cover=Rock::clay;district=L::playa;}
        double spit=ramp(1470.,1506.,z)*ramp(1620.,1578.,z);
        double barX=1441.+99.*std::sin(.020*(z-1481.))-.13*(z-1550.);
        double sand=spit*ramp(27.+9*grain,7.,std::abs(x-barX+4*grain));
        double island=ramp(1619.,1668.,z)*ramp(1780.,1745.,z);
        double offset=x-1588.+11*warp+7*grain+12.*std::sin(.031*(z-1698.));
        sand=std::max(sand,island*ramp(31.+6*grain,8.,std::abs(offset)));
        h=std::lerp(h,98.+3*grain+chip,sand);
        if(sand>.25){cover=Rock::sand;district=L::dunes;}
        // A detached carbonate rim on the shelf, open to the east.
        double a=x-1676.+3*grain+6*std::sin((z-1564.)*.072),b=z-1564.+4*chip;
        double r=std::hypot(a/48.,b/67.);
        double gap=ramp(8.,29.,a)*ramp(22.,12.,std::abs(b));
        double rim=ramp(.32,.06,std::abs(r-1.))*(1.-gap);
        h=std::lerp(h,94.7+1.3*grain+.91*chip,rim);
        if(rim>.18){cover=Rock::limestone;district=L::playa;}
    }
    s.blend(edge,h,cover,district);
}

// Suppress the added relief on the existing hydraulic controls.
// Weights go continuously to zero before reaching any protected edge.
double influence(double x,double z) {
    auto outside=[&](double cx,double cz,double dx,double dz) {
        return ramp(0.,50.,std::max(std::abs(x-cx)-dx,std::abs(z-cz)-dz));
    };
    return ramp(812.,871.,x)*ramp(1856.,1738.,x)*ramp(384.,485.,z)*ramp(1920.,1798.,z)*
           outside(910.,992.,94.,68.)*outside(1088.,1152.,128.,128.)*
           outside(1184.,1468.,92.,92.);
}

// Short authoring pass at 4 m on the actual six-neighbour triangle
// lattice. Route flux proxies down exposed slopes, retaining sinks.
// Do not infer physical channels or modify the original water owners.
void weather(std::span<L::Station> land,const LandformBlueprint &b) {
    if(b.incision==0. && b.diffusion==0.)return;
    struct Drain {
        int k,to;
        double slope,mean;
    };
    std::vector<Drain> drainage;
    std::vector<int> area(land.size(),1);
    constexpr int n=L::n;
    for(int j=1;j<n-1;++j)for(int i=1;i<n-1;++i) {
        int k=i+j*n;
        auto province=land[k].province;
        if(province!=L::rift && province!=L::caldera && province!=L::icefield)continue;
        double drop=0,mean=0;
        int to=k;
        for(int step:{-n-1,-n,-1,1,n,n+1}) {
            int h=land[k+step].elevation;
            double slope=(land[k].elevation-h)*(std::abs(step)>n?.7071067811865475:1.);
            if(slope>drop){drop=slope;to=k+step;}
            mean+=h;
        }
        drainage.push_back({k,to,drop,mean/6.});
    }
    std::sort(drainage.begin(),drainage.end(),[&](Drain a,Drain b){
        return land[a.k].elevation>land[b.k].elevation;
    });
    for(auto [k,to,slope,mean]:drainage) {
        if(k!=to)area[to]+=area[k];
        auto &a=land[k];
        double erodibility=a.cover==Rock::granite?.16:a.cover==Rock::sandstone?.26:
                           a.cover==Rock::shale?.88:.62;
        double incision=b.incision*erodibility*std::sqrt(double(area[k]));
        double y=a.elevation-slope*std::min(.48,incision)+b.diffusion*erodibility*(mean-a.elevation);
        a.elevation=std::int16_t(std::round(y));
    }
}
}
Landscape LandformBlueprint::preview(const spatial::Geology &g) const {
    Landscape result(g,true,true,Landscape::Recipe::rugged);
    compose(result,g.regionSeed());
    return result;
}
void LandformBlueprint::compose(Landscape &land,unsigned seed) const {
    valid(calderaRise>=40. && calderaRise<=260. && relief>=30. && relief<=230. &&
          jointSpacing>=24. && jointSpacing<=70. && std::abs(strike)<=.45 &&
          incision>=0. && incision<=.5 && diffusion>=0. && diffusion<=.25 &&
          (margin==Margin::seeded || margin==Margin::inland || margin==Margin::shore));
    unsigned key=mix(seed^0xc3525931u);
    bool coastal=margin==Margin::shore || (margin==Margin::seeded && (mix(seed^0xbca52694u)>>30)==0);
    for(int j=1;j<L::n-1;++j)for(int i=1;i<L::n-1;++i) {
        double x=L::x0+i*L::pitch,z=L::z0+j*L::pitch;
        double w=influence(x,z);
        // Follow the pre-existing low pass at the eastern margin.
        // A long blend into the old upland here creates a false sill.
        if(coastal && x>1738.)w=std::lerp(w,ramp(1856.,1832.,x),
                                        ramp(1738.,1804.,x)*ramp(188.,54.,std::abs(z-1096.)));
        if(!w)continue;
        auto &a=land.data[j*L::n+i];
        Surface s{a.elevation/16.,a.cover,a.province};
        Site p{x,z,noise(x,z,113,key),noise(x,z,39,key+1),noise(x,z,12,key+2),key};
        if(z<884.)icePass(s,p);
        if(z>1220.)meadows(s,p);
        if(x>1060.) {
            tableland(s,p,*this);
            if(z<1390.)chalk(s,p,*this);
            if(z<1100.)volcanic(s,p,*this);
            if(z>1390.)sandSea(s,p);
            if(coastal && z>880.)shore(s,p);
        }
        if(w>=.5){a.cover=s.rock;a.province=s.province;}
        double q=std::round(std::lerp(double(a.elevation),16.*s.h,w));
        valid(q>=INT16_MIN && q<=INT16_MAX);
        a.elevation=std::int16_t(q);
    }
    weather(land.data,*this);
}
spatial::Geology::View Landscape::landmark(unsigned index) const {
    valid(index<landmarks);
    struct Look {int x,z;double lift;int tx,tz;double above;const char *name;};
    static constexpr Look path[]={
        {1044,1736,5,840,1500,6,"Willow Reach"},
        {1124,1696,100,976,1588,0,"Old Meanders"},
        {944,820,66,1012,640,9,"Lost Ice Pass"},
        {1136,876,124,1312,1012,4,"Chalk Downs"},
        {1296,888,266,1508,712,42,"Cinder Crown"},
        {1536,936,144,1536,732,9,"Black Tongue"},
        {1404,1240,139,1576,1148,12,"The Labyrinth"},
        {1464,1460,20,1576,1244,18,"Sunken Flats"},
        {1364,1676,35,1676,1584,12,"Amber Sea"},
        {1388,1412,355,1500,1136,0,"Rift Panorama"}
    };
    static_assert(std::size(path)==landmarks);
    static constexpr Look coast[]={
        {1616,1168,118,1412,1092,8,"Riven Cape"},
        {1716,1308,127,1580,1112,18,"Gannet Stacks"},
        {1632,1536,112,1412,1372,7,"Three Mouths"},
        {1684,1772,171,1472,1548,0,"Gull Spit"}
    };
    // The shelf cross-section survives cache retirement. No extra
    // recipe state or random stream is needed to choose the route.
    bool coastal=station((1768-x0)/pitch,(1120-z0)/pitch).province==playa;
    const auto &v=coastal && index>=6?coast[index-6]:path[index];
    auto point=[&](int x,int z,double lift){
        return spatial::Vec{double(x),height((x-x0)/pitch,(z-z0)/pitch)+lift,double(z)};
    };
    return {point(v.x,v.z,v.lift),point(v.tx,v.tz,v.above),v.name};
}
}
