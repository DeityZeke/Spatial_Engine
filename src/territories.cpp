#include "geology.hpp"
#include "riverlands.hpp"
#include "geology_noise.hpp"

namespace spatial {
namespace {
using namespace geology_detail;

// Distinct unsigned seed streams leave the template and accepted landmarks
// stable when a different responsibility consumes more samples.
enum Stream:unsigned {boundary=0x13e5a,upland=0x559ac,bedding=0x948be,river=0xc17d2,
                       karst=0xe231a,deposit=0xe9da2,climate=0xfda9b};
double pick(unsigned s,unsigned tag) {return double(mix(s+tag)>>8)/8388608.-1;}
double support(double x,double z,bool organic=false) {
    // Preserve the old hydrograph and views around the excavated reach.
    double d=std::max(std::abs(x+880.),std::abs(z-16.));
    if(organic) {
        // Enclose the old control, rounding the collar and feathering
        // the eastern join over a variable width along the valley.
        d=std::hypot(x+880.,z-16.);
        return (1-ramp(-735.+82*noise(z,0,276,471),-500.,x))*ramp(136.,344.,d);
    }
    return (1-ramp(-680.,-500.,x))*ramp(96.,220.,d);
}
struct Band {
    unsigned id;
    double mix; // increasing through the nearest interior boundary
    unsigned cut;
    double seam() const {return 2*std::min(mix,1.-mix);}
    double after(unsigned i) const {return cut==i?mix:double(cut>i);}
};
Band band(double t,double other,unsigned seed) {
    // Bending by the transverse coordinate preserves every one-axis run.
    // A second, slower field gives each transition its own local thickness.
    double v=t+89*noise(other,0,381,seed)+21*noise(other,0,104,seed+1);
    unsigned cut=unsigned(std::clamp(int(std::floor((v+500)/1000))+2,1,3));
    double half=76+25*noise(other,0,208,seed+cut+1);
    return {unsigned(std::clamp(int(std::floor(v/1000))+2,0,3)),
            ramp(-half,half,v+2000-1000*cut),cut};
}
struct Zone {const char *name; double warmth,moisture;};
constexpr Zone templatePlan[]={
    {"Ice Gate",.12,.75},{"High Fells",.25,.57},{"Upper Vale",.37,.69},{"Stoneback",.25,.47},
    {"Folded Hills",.47,.43},{"Oak Downs",.53,.68},{"Headwaters",.47,.83},{"Rain Shadow",.59,.29},
    {"Great Bend",.64,.84},{"Low Meadow",.66,.75},{"Ochre Country",.68,.38},{"Eastern Peaks",.34,.47},
    {"Lime Country",.63,.69},{"Green Shelf",.66,.63},{"Lake District",.58,.79},{"Prairie",.69,.48}
};
double glacier(double z,unsigned s) {
    return -1490+132*pick(s,1)+82*noise(0,z,340,s+2)+24*noise(0,z,120,s+3);
}
double stream(double z,unsigned s) {
    return -1530+80*pick(s,4)+73*noise(0,z,198,s+2)+21*noise(0,z,97,s+3);
}
struct Gallery {
    double x,z;
    unsigned seed;
    explicit Gallery(unsigned s):x(std::floor(-1470+126*pick(s,1))+.5),
                                 z(std::floor(1470+132*pick(s,2))+.5),seed(s) {}
    double axis(double v) const {return 12*noise(v,0,93,seed+3)+2*noise(v,0,22,seed+4);}
    Vec point(double v,double y) const {return {x+axis(v),y,z+v};}
};
// Clip rounded bedrock features in the same convention as the GEO1 openings.
std::pair<int,int> interval(double a,double b) {
    return {int(std::ceil(a-.5)),int(std::ceil(b-.5))};
}
}
Geology::Territory Geology::habitat(double x,double z,double h) const {
    records::valid(natural && x>=-2000 && x<2000 && z>=-2000 && z<2000 && std::isfinite(h));
    unsigned s=mix(regional^climate);
    // Broad maritime influence, a dry lee and altitude-dependent cooling.
    // These are generation tendencies. Neither humidity nor water is owned here.
    double ridge=x+810+318*noise(x,z,606,s+7);
    double temp=std::clamp(.61+.000101*z-.00225*(h-60)+.14*noise(x,z,518,s),0.,1.);
    double wet=std::clamp(.74-.37*ramp(-320.,1430.,ridge)+.26*noise(x,z,490,s+1)
                  +.13*noise(x,z,142,s+2)+.12*(1-ramp(35.,88.,h)),0.,1.);
    constexpr const char *names[]={"Alpine","Cold heath","Pine forest","Mixed forest","Wet meadow",
                                  "Grassland","Dry scrub","Open woods","River margin"};
    bool margin=x< -1100 && z>210 && z<840 && h<43 && std::abs(x-stream(z,mix(regional^river)))<38;
    if(riverlands()) {
        auto p=Riverlands{regional}.at(x,z);
        margin=p.bank()<18;
        double influence=1-ramp(16.,192.,p.bank());
        wet=std::clamp(wet+.34*influence+.21*ramp(1000.,1520.,z)*(1-ramp(-1200.,-300.,x))
                       -.2*ramp(450.,1300.,x)*(1-ramp(-620.,300.,z)),0.,1.);
    }
    unsigned id=h>175 || temp<.19?0:margin?8:temp<.34?1:wet>.73 && h<53?4:
                wet<.34?6:temp<.51 && wet>.51?2:wet>.61?3:wet>.48?7:5;
    double edge=std::min({std::abs(wet-.34),std::abs(wet-.48),std::abs(wet-.61),
                          std::abs(temp-.34),std::abs(temp-.51)});
    return {id,names[id],1.-ramp(.0,.052,edge),temp,wet,support(x,z,true)};
}

Geology::Territory Geology::territory(double x,double z) const {
    records::valid(regional && x>=-2000 && x<2000 && z>=-2000 && z<2000);
    if(natural)return habitat(x,z,relief(x,z));
    unsigned s=mix(regional^boundary);
    auto a=band(x,z,s),b=band(z,x,s+9);
    unsigned i=a.cut-1+4*(b.cut-1);
    auto sample=[&](double Zone::*field,unsigned key) {
        auto row=[&](unsigned j) {
            return std::lerp(templatePlan[j].*field,templatePlan[j+1].*field,a.mix);
        };
        return std::clamp(std::lerp(row(i),row(i+4),b.mix)+.085*noise(x,z,176,key),0.,1.);
    };
    unsigned slot=a.id+b.id*4;
    return {slot,templatePlan[slot].name,std::max(a.seam(),b.seam()),
        sample(&Zone::warmth,mix(regional^climate)),sample(&Zone::moisture,mix(regional^climate)+1),
        support(x,z)};
}

Geology::Western Geology::west(double x,double z) const {
    Western out;
    out.weight=support(x,z,natural);
    if(!out.weight)return out;
    unsigned s=mix(regional^boundary),rock=mix(regional^bedding);
    // Older saves retain their rectangular plan. In the new recipe
    // overlap a curving glacial trough, strike belt, river and limestone
    // highland independently of ecological labels.
    Band a{},b{};
    if(!natural){a=band(x,z,s);b=band(z,x,s+9);}
    auto rough=noise(x,z,9,rock+1)+.36*noise(x,z,3.9,rock+2);
    auto drift=noise(x,z,56,rock+3);
    auto large=noise(x,z,157,rock+4);
    double dx=a.after(1);
    double north=1-b.after(1),folds=b.after(1)*(1-b.after(2)),plain=b.after(2)*(1-b.after(3)),limeWeight=b.after(3);
    if(natural) {
        double driftX=x+1400+133*large;
        double bend=163*noise(x,z,387,s)+62*drift;
        double centre=std::abs(x-glacier(z,mix(regional^upland)));
        north=1-ramp(-1190.,-586.,z+.31*driftX+bend+.22*centre);
        double riverWidth=std::abs(x-stream(z,mix(regional^river)));
        double flood=ramp(-323.,350.,z+.25*driftX-.46*riverWidth+bend);
        limeWeight=ramp(740.,1240.,z-.18*driftX+.85*bend);
        Gallery g(mix(regional^karst));
        limeWeight=std::max(limeWeight,1-ramp(228.,433.,std::hypot(x-g.x,z-g.z)));
        folds=(1-north)*(1-flood)*(1-limeWeight);
        plain=(1-north)*flood*(1-limeWeight);
        north*=1-limeWeight;
        dx=ramp(-1260.,-654.,x-.17*z+119*large+72*drift);
        double lead=std::max({north,folds,plain,limeWeight});
        b.id=lead==north?0:lead==folds?1:lead==plain?2:3;
    }
    auto y0=0.,y1=0.,y2=0.,y3=0.;
    out.fold=12*large+3*drift;
    out.cover=Rock::soil;
    out.mantle=3;
    // Ore follows its own short fracture segments. It can pass under a
    // terrace or a different rock cap without depending on surface cover.
    unsigned ore=mix(regional^deposit);
    if(std::abs(noise(x,z,99,ore))<.036 && noise(x,z,72,ore+1)>.16)
        out.ore=-42+26*noise(x,z,116,ore+2);
    if(north>0) {
        // A broad, glacially scoured path, steep shoulders, paired margins
        // and an interrupted arc of unconsolidated debris at the lower end.
        unsigned ice=mix(regional^upland);
        double u=x-glacier(z,ice),dist=std::abs(u);
        double floor=79-.051*(z+1200)+11*large+3*drift;
        double valley=ramp(55.,276.,dist+13*drift);
        double ridge=1.-std::abs(noise(x+52*large,z,123,ice+7));
        double bed=floor+valley*(93+107*sq(ridge)+31*large+14*drift);
        double edge=std::abs(dist-95-9*drift-8*large);
        double side=(1.-ramp(0.,33.,edge))*(1.-ramp(-1270.,-1145.,z));
        double arc=std::hypot(u,z+1260)-114-9*drift;
        double terminal=ramp(-1280.,-1200.,z)*(1.-ramp(0.,38.,std::abs(arc)))*
            ramp(6.,44.,std::abs(u+29));
        double debris=std::max(side,terminal)*(20+6*large+2*drift);
        y0=std::lerp(bed+debris,106+52*large+39*ridge+18*drift,dx)+rough*(1+valley*3);
        if(b.id==0) {
            if(dx<.5 && debris>1.) {
                out.cover=Rock::gravel;
                out.mantle=int(std::round(debris));
            } else if(y0>158+rough*4)out.cover=Rock::granite;
        }
    }
    if(folds>0) {
        // Eroded tilted beds. The same geological coordinate controls
        // asymmetry at the surface and the continuation of subsurface bands.
        double shift=37*large+21*drift+5*rough;
        double axis=x+.31*z+shift+180*pick(rock,33);
        double q=axis/205-std::floor(axis/205);
        double fold=ramp(0.,.17,q)*(1.-ramp(.17,1.,q));
        double ridge=fold*(83+31*large+11*drift);
        y1=std::lerp(67+30*large+ridge,71+19*large+5*drift,dx)+1.5*rough;
        out.fold+=natural?.21*(axis+1480)*folds:.21*(axis+1480)*b.after(1)*(1-b.after(2));
        if(b.id==1) {
            if(dx<.5 && q<.22 && q>.035) {
                out.cover=Rock::sandstone;
                out.mantle=6;
            }
        }
    }
    if(plain>0) {
        // A dry, gently falling sheet. The active incised path and an old
        // abandoned bend both affect the actual bed and cover.
        unsigned meander=mix(regional^river);
        double u=x-stream(z,meander),d=std::abs(u);
        double east=x+1300+56*pick(meander,5),south=z-510-78*pick(meander,6);
        double bend=std::hypot(east+.17*south,.83*south)-113+13*drift+8*large;
        // Erosion cuts away the former neck on the main channel side.
        // Depth, clay and width all taper to zero at the two buried tips.
        double scar=ramp(-67.,51.,east+6*drift)*ramp(32.,112.,u);
        double width=(12+13*scar+7*drift+4*large)*(.6+.4*scar);
        double old=scar*(1.-ramp(0.,width,std::abs(bend)));
        double bank=(1.-ramp(0.,24.,std::abs(d-26-3*drift)));
        double channel=1.-ramp(6.,23.,d+3*drift);
        double base=46-.009*z+2.1*large+.65*drift+.19*rough;
        y2=base-8*channel+bank*(3.7+drift)-6.2*old+dx*(15+12*large+6*drift);
        if(b.id==2) {
            if(channel>.34)out.cover=Rock::gravel;
            else if(old>.22)out.cover=Rock::clay;
            else if(bank>.38)out.cover=Rock::sand;
        }
    }
    if(limeWeight>0) {
        unsigned lime=mix(regional^karst);
        Gallery hall(lime);
        double v=z-hall.z,axis=hall.axis(v);
        double u=x-hall.x-axis;
        double flank=std::hypot((x-hall.x)/213,v/197);
        double plain=82+21*large+11*drift+.9*rough;
        // Independently centred dolines on a soluble plateau. Every
        // depression fades to unchanged terrain inside its placement cell.
        int i=int(std::floor(x/136)),j=int(std::floor(z/136));
        unsigned f=hash(i,j,lime+15);
        double d=std::hypot(x-136*i-68-10*pick(f,0),z-136*j-68-10*pick(f,1));
        double bowl=(1-ramp(3.,43+8*pick(f,3),d+2*rough))*(17+9*pick(f,4));
        y3=std::lerp(plain+28-1.1*bowl,65+13*large+7*drift-bowl*.32,dx);
        if(natural && x< -1500 && z>1080 && z<1650) {
            // Solution along crossing joints separates fluted limestone cones.
            double cone=0;
            for(unsigned k=0;k<6;++k) {
                unsigned key=mix(lime+41+k);
                double a=x+1830.-(k%3)*92.-29.*pick(key,0);
                double b=z-1255.-(k/3)*142.-52.*pick(key,1);
                double q=std::hypot(a+.18*b,.83*b)/(64.+15.*pick(key,2));
                double lip=1.-ramp(.04,1.,q+.07*rough+.05*drift);
                cone=std::max(cone,(56.+21.*pick(key,3))*lip*lip);
            }
            y3+=cone;
        }
        if(b.id==3 && dx<.5) {
            out.capBottom=24;
            out.cap=Rock::limestone;
            out.mantle=bowl>10?4:int(std::clamp(2.+3*drift+rough,0.,5.));
            if(bowl>10)out.cover=Rock::clay;
        }
        if(flank<1.) {
            // Weather the carbonate cap along an irregular crest and
            // resistant side ribs. Erode two deep saddles between lobes.
            double fluting=noise(u,v,18,lime+27);
            double margin=std::hypot(u*1.38,v)-93+3*rough+9*drift+5*fluting;
            double crest=1.-ramp(-23.,12.,margin);
            double buttress=std::abs(u-15*drift)+8*fluting+3*rough;
            double spine=(1.-ramp(10.,53.,buttress))*(1.-ramp(39.,91.,std::abs(v)));
            double teeth=18*(1.-ramp(3.,21.,std::abs(u+19+.3*v)+3*rough))+
                         12*(1.-ramp(0.,20.,std::abs(u-28)+fluting*5));
            double head=32+19*spine+teeth+4*large+4*drift+2*rough+8*fluting;
            double top=85+.016*v+drift+rough*.75+crest*head;
            double shoulder=ramp(35.,95.,std::abs(u))*(1.-ramp(105.,150.,std::abs(u)));
            top+=shoulder*(18+16*drift+19*fluting+8*large+4*rough);
            if(v>126.) {
                double fin=std::abs(u+.43*(v-150)+6*fluting+2*rough);
                top+=ramp(126.,147.,v)*(1-ramp(5.,25.,fin))*(25+8*fluting+4*drift+2*rough);
            }
            y3=std::lerp(y3,top,1.-ramp(.70,1.,flank));
            if(flank<.72) {
                out.cap=Rock::limestone;
                out.capBottom=47;
                out.mantle=int(std::clamp(1.+2*rough,0.,3.));
                // Passage widens into a two-lobed room. A skylight cuts a
                // second interval through the arch at one side. Keep floor
                // and pendant tips independent, with one fused pillar.
                double room=1-ramp(10.,49.,std::abs(v));
                double width=10.8+1.3*rough+2.4*drift+room*16.;
                double t=1.-sq(u/width);
                double bed=87.+.016*v+.5*rough+drift;
                if(t>0 && std::abs(v)<117) {
                    double h=(17.+11*room+2*drift+rough)*std::sqrt(t);
                    double floor=bed+4.*(1.-std::sqrt(t)),roof=bed+h;
                    if(room>0) {
                        for(unsigned k=0;k<5;++k) {
                            double tx=(k%2?1.:-1.)*(9+2*k+pick(lime,27+k)*2);
                            double tz=-24+12.*k+pick(lime,42+k)*3;
                            double radius=std::hypot(u-tx,v-tz);
                            floor+=(1-ramp(0.,6.,radius))*(k==2?24:9+3*pick(lime,63+k));
                            roof-=(1-ramp(0.,5.,radius))*(k==2?22:10+4*pick(lime,74+k));
                        }
                    }
                    out.hall=interval(floor,roof);
                }
                // A blind lateral gallery follows a joint off the main bore.
                if(natural && u>0 && u<54 && !out.hall.second) {
                    double w=(v-34.-u*.22-2*drift)/7.5;
                    double r=1-w*w-sq(std::max(0.,u-36.)/18.);
                    if(r>0)out.hall=interval(94.-5*std::sqrt(r),94.+7*std::sqrt(r));
                }
                double hole=std::hypot(u-8.,v+6.);
                if(hole<8+.7*rough)out.shaft=interval(100.,220.);
            }
        }
    }
    if(natural)out.height=y0*north+y1*folds+y2*plain+y3*limeWeight;
    else out.height=std::lerp(std::lerp(y0,y1,b.after(1)),std::lerp(y2,y3,b.after(3)),b.after(2));
    return out;
}

Geology::View Geology::westView(unsigned i) const {
    records::valid(regional && i<westViews);
    unsigned ice=mix(regional^upland),plain=mix(regional^river);
    Gallery hall(mix(regional^karst));
    auto hill=[&](double x,double z,double minY) {return Vec{x,std::max(minY,relief(x,z)+18),z};};
    switch(i) {
        case 0:return {hill(glacier(-1120,ice)-68,-1120,241),{glacier(-1590,ice),98,-1590},"Ice Gate"};
        case 1:return {hill(-1780,-835,242),{-1420,92,-482},"Folded Hills"};
        case 2:return {hill(stream(437,plain)-162,279,129),{stream(460,plain)+51,38,463},"Great Bend"};
        case 3:return {hill(-1460-56*pick(plain,5),682+78*pick(plain,6),219),
                       {-1280-56*pick(plain,5),41,510+78*pick(plain,6)},"Old Channel"};
        case 4:if(natural)return {hill(-1840,1110,208),{-1680,115,1340},"Cone Karst"};
               return {hill(-1690,1127,216),{-1580,87,1340},"Doline Field"};
        case 5:return {hill(hall.x-92,hall.z-185,199),hall.point(0,114),"Limestone Gate"};
        case 6:{
            auto p=hall.point(-111,91)+Vec{-12,0,0};
            p.y=std::max(p.y,double(surface(int(std::floor(p.x)),int(std::floor(p.z))))+2.5);
            return {p,hall.point(-89,96),"North Arch"};
        }
        case 7:return {hall.point(-8,99)+Vec{6,0,0},hall.point(-6,118)+Vec{8,0,0},"Skylight Hall"};
        default:return {hall.point(64,91),hall.point(137,102),"South Arch"};
    }
}
} // namespace spatial
