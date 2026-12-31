#include "landscape.hpp"
#include "riverlands.hpp"
#include "landforms.hpp"
#include "lake_beds.hpp"

namespace formations {
namespace {
using spatial::Rock;
using L=Landscape;
using P=LandscapePlan;
using spatial::records::valid;

double sq(double x) {return x*x;}
double ease(double low,double high,double t) {
    double u=std::clamp((t-low)/(high-low),0.,1.);
    return u*u*(3.-2.*u);
}
unsigned mix(unsigned n) {
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;
    return n^(n>>16);
}
double randomAt(unsigned key,unsigned address,unsigned channel) {
    return double(mix(key^(0x9e3779b9u*address)^(0xb5297a4du*channel))>>8)/16777216.;
}
double texture(unsigned seed,double x,double z,double period) {
    int i=int(x/period),j=int(z/period);
    double u=ease(i,i+1,x/period),v=ease(j,j+1,z/period);
    auto at=[&](int a,int b){return randomAt(seed,unsigned(a),unsigned(b))*2.-1.;};
    return std::lerp(std::lerp(at(i,j),at(i+1,j),u),std::lerp(at(i,j+1),at(i+1,j+1),u),v);
}
double spine(double z) {
    return 609.+.094*(z-1030.)+36.*std::sin(.009*z)+21.*std::cos(.017*z);
}
double thalweg(double z) {
    // Keep the sweep below one station laterally per step downhill.
    return 891.+.068*(z-1152.)+31.*std::sin(z*.017)+12.*std::cos(z*.031);
}
double bluff(double z) {
    return 1355.+.108*(z-940.)+58.*std::cos(z*.010);
}

// Relative relief is accumulated within a province. Warping affects the
// profiles, never station coordinates or the identity of a solution.
struct Relief {
    double peak{},spur{},mesa{},gully{},fin{},knoll{},hollow{},tor{};
    double drumlin{},kettle{},hummock{},dune{};
    void include(const P::Feature &p,double x,double z,double weather,bool raw,bool connected) {
        double dx=x-p.x,dz=z-p.z;
        double u=(dx*p.ca+dz*p.sa)/p.rx,v=(dz*p.ca-dx*p.sa)/p.rz;
        if(std::max(std::abs(u),std::abs(v))>=1.)return;
        auto envelope=[](double a){return std::max(0.,1.-a);};
        double radial=u*u+v*v;
        switch(p.form) {
        case P::peak: {
            // Two exposed facets and a serrated cross-ridge at the apex.
            double r=std::max({std::abs(u),std::abs(v),std::abs(.73*u+.84*v),
                               std::abs(.62*u-.71*v)});
            peak=std::max(peak,p.rise*envelope(r)*(1.+(raw?.11:.07)*weather));
            break;
        }
        case P::spur:
            spur=std::max(spur,p.rise*envelope(std::abs(v+.14*u))*(1.-u*u)*(1.-v*v));
            break;
        case P::mesa: {
            double d=std::max({std::abs(u),std::abs(v),.77*std::abs(u+v),.63*std::abs(u-v)});
            // Recessed upper sandstone face and outward-stepping apron.
            double r=d+(raw?.082:.052)*weather*(1.-d);
            double lip=raw?.28*ease(1.,.72,r)+.23*ease(.74,.64,r)+.49*ease(.56,.44,r)
                          :.21*ease(1.,.81,r)+.26*ease(.82,.73,r)+.53*ease(.64,.53,r);
            mesa=std::max(mesa,p.rise*lip*(1.+.035*v));
            break;
        }
        case P::gully:
            gully=std::max(gully,p.rise*(1.-u*u)*(1.-v*v)*
                    envelope(std::abs(v+.16*std::sin(4.*u)))*(1.-.35*u));
            break;
        case P::fin:
            // Yardang nose to the west, a tapering tail to the east.
            fin=std::max(fin,p.rise*envelope(radial)*(1.-.55*u)*(1.-v*v));
            break;
        case P::knoll: knoll=std::max(knoll,p.rise*sq(envelope(radial)));break;
        case P::hollow: {
            double rim=ease(.22,.61,radial)*ease(1.,.61,radial);
            hollow+=p.rise*(.17*rim*(1.-u)-sq(envelope(1.85*radial)));break;
        }
        case P::tor: tor=std::max(tor,p.rise*ease(1.,.08,radial));break;
        case P::drumlin: {
            // Short blunt head, long tail. Material follows the tilted flank.
            double lateral=v/(.76-.23*u);
            double hill=envelope(u*u+lateral*lateral);
            drumlin=std::max(drumlin,p.rise*hill*(.82-.56*u));
            break;
        }
        case P::kettle: kettle=std::max(kettle,p.rise*sq(envelope(radial)));break;
        case P::hummock: hummock=std::max(hummock,p.rise*sq(envelope(radial)));break;
        case P::dune: {
            // The long axis lies across the transport direction. The
            // leeward slip face is steeper than the windward ramp.
            double crest=.31+.14*std::sin(6*u)+.08*weather;
            if(connected)crest=.07+.48*u*u+.13*std::sin(5*u+p.x)+.08*weather;
            double face=v<crest?(v+1.)/(crest+1.):(1.-v)/(1.-crest);
            double taper=connected?ease(1.,.24,std::abs(u)):ease(1.,.70,std::abs(u));
            dune=std::max(dune,p.rise*face*taper);
            break;
        }
        default: valid(false);
        }
    }
};

// Regional influences only shape the starting ground. The compact
// result remains one elevation and one cover material per station.
void regionalRelief(double x,double z,double field,double macro,double w,const Relief &p,
                    double &h,Rock &rock,L::Province &name) {
    if(x<950 || z<480 || z>1800)return;
    // Former ice path along +Z. A winding gravel ridge crosses the
    // field of streamlined till hills and spills onto a lower apron.
    if(z<940) {
        double u=x-1138,v=z-722;
        double d=sq((u-10.*macro)/166.)+sq(v/213.);
        if(d>=1.)return;
        double blend=ease(1.,.47,d);
        double axis=u-14.*std::sin(v*.039)-7.*std::cos(v*.074);
        double spread=ease(24.,103.,v);
        double ridge=ease(23.,1.,std::abs(axis)+2.*w)*(1.-spread);
        double terrace=124.-.031*v+1.7*macro+.47*w-5.*spread;
        double hill=p.drumlin-p.kettle+ridge*13.;
        h=std::lerp(h,terrace+hill,blend);
        if(blend>.46) {
            name=L::foreland;
            if(ridge>.18 || (spread>.45 && std::abs(axis)<spread*69.+field*15.))
                rock=std::abs(axis)>25.+7.*macro?Rock::sand:Rock::gravel;
            else rock=p.kettle>.95?Rock::clay:Rock::soil;
        }
        return;
    }
    if(z<=1300)return;
    // Continuous warmth and wetness tendencies are authoring hints.
    // They are not stored water, soil saturation or weather readings.
    double warm=1.-ease(93.,185.,h);
    double moisture=ease(1520.,1100.,x+38.*macro+16.*field);
    if(x<1390) {
        double u=x-1184,v=z-1468;
        double d=sq((u+.22*v)/180.)+sq(v/136.)+.04*field+.053*macro;
        if(d>=1.)return;
        double blend=ease(1.,.56,d);
        double bank=ease(.27,.51,d+.025*w);
        double floor=88.+.40*d+.28*field+.12*w+.09*macro;
        double hummock=p.hummock*(.65+.35*moisture);
        h=std::lerp(h,floor+bank*2.6+hummock,blend);
        if(blend>.48) {
            name=L::marsh;
            rock=moisture>.48 && bank<.5 && hummock<.65?Rock::clay:Rock::soil;
        }
        return;
    }
    // A sand apron below the sandstone escarpments. The lee of each
    // crest grades into a bare trough or a gravel window at the margin.
    double u=x-1584,v=z-1640;
    double d=sq((u+.12*v)/186.)+sq(v/144.)+.035*field;
    if(d>=1.)return;
    double blend=ease(1.,.50,d);
    double dry=(1.-moisture)*(.84+.16*warm);
    double apron=104.-.075*v+.017*u+1.7*macro+.54*field;
    h=std::lerp(h,apron+dry*p.dune,blend);
    if(blend>.48) {
        name=L::dunes;
        rock=dry*blend>.61 || p.dune>2.?Rock::sand:Rock::gravel;
    }
}

// Proposed overflow wash. The hydraulic fixture independently measures
// storage and wet apertures on this rounded relief, including the saddle.
void spillway(double x,double z,double field,double &h,Rock &rock,L::Province &name) {
    double dz=std::abs(z-988.);
    if(x<864. || x>=1024. || dz>=44.)return;
    if(x<876.) {
        if(dz==0. && x>864.)h=96.1875+(x-864.)/64.;
        return;
    }
    double proposed;
    if(x<940.) {
        if(dz>20.)return;
        double lip=96.375-(x-876.)/64.;
        proposed=dz==0?lip:99.25+std::max(0.,field)*.625+.13*(dz-4.);
        h=std::lerp(proposed,h,ease(4.,20.,dz));
        if(dz<=4.)rock=Rock::gravel;
    } else {
        bool plain=x>=968.;
        double center=plain?984.:952.;
        double dx=std::abs(x-center)/(plain || x>center?16.:12.);
        double q=dz/20.;
        double centerY=plain?95.125:94.875;
        double rim=std::max(dx,q);
        double bed=centerY+(.48+.10*field)*(sq(dx)+sq(q))+
            (3.6+.3*field)*ease(.64,1.,rim);
        if(dz==0. && x<1000.) {
            if(x==940.)bed=95.375;
            else if(x==968.)bed=95.6875;
            else if(plain)bed=95.125+.0625*dx;
            else bed=94.875+sq(dx)*.375;
        }
        if(dz>=20. || x>=1000. || ((x==940. || x==968.) && dz>0.))
            bed=99.25+.48*(1.+field);
        proposed=std::lerp(bed,102.5+field,ease(0.,14.,std::max(x-1000.,dz-20.)));
        h=std::lerp(proposed,h,ease(20.,44.,std::max(x-980.,dz)));
        if(dz<=20. && x<=1000.)rock=plain && x>=972.?Rock::clay:Rock::soil;
    }
    if(dz<=20. && x<=1000.)name=L::wash;
}
L::Station sample(const spatial::Geology &g,int ix,int iz,std::span<const P::Feature> features,bool raw,bool regional,bool connected) {
    double x=L::x0+ix*L::pitch,z=L::z0+iz*L::pitch;
    unsigned key=g.seed();
    double macro=texture(key+1,x,z,107),field=texture(key+2,x,z,48);
    double w=texture(key+3,x,z,21),chip=texture(key+4,x,z,9);
    double mountain=std::abs(x-spine(z)+field*(raw?22.:13.)+(raw?7.:4.)*w);
    double river=std::abs(x-thalweg(z));
    double rockSide=x-bluff(z)+(raw?20.:16.)*field;
    double dry=ease(-85.,98.,rockSide)*ease(1850.,1470.,z);
    double high=ease(262.,46.,mountain);
    double broad=110.-.026*(z-1152.);
    double rolling=raw?9.*macro+3.5*field+.8*w+.34*chip:7.*macro+2.4*field+.5*w+.18*chip;
    Relief p;
    for(auto &f:features)p.include(f,x,z,w,raw,connected);
    double divide=(raw?164.:142.)*sq(std::max(0.,1.-mountain/(raw?270.:285.)));
    double shoulder=high*(raw?41.+29.*macro+9.*w+5.*chip:35.+23.*macro+6.*w+2.8*chip);
    double massif=divide+shoulder+p.peak+p.spur;
    // Finer incisions run across the main trend. Multiple scales and
    // slanted branch axes break up the softer eastern slopes.
    double bank=ease(-34.,120.,rockSide);
    double ravine=std::max(0.,1.-std::abs(field+.4*w)*2.);
    double clay;
    if(raw) {
        double scarp=13.+81.*bank+22.*macro+10.*field+5.*w+2.*chip;
        clay=scarp+p.mesa+p.fin-31.*ravine-7.*std::abs(chip);
    } else {
        double scarp=13.+69.*bank+15.*macro+6.*field+3.*w+1.2*chip;
        double dissected=scarp-19.*ravine-4.*std::abs(chip);
        // A resistant upper bed damps fine gullies, leaving tilted caps.
        clay=std::lerp(dissected,73.+8.*macro,ease(15.,46.,p.mesa))+p.mesa+p.fin;
        p.gully*=ease(51.,15.,p.mesa);
    }
    double h=broad+rolling+massif+dry*clay+p.knoll+p.hollow+p.tor-p.gully;
    L::Province name=dry>.45?L::badlands:high>.74?L::crests:high>.14?L::foothills:L::plains;
    Rock rock=Rock::soil;
    if(dry>.43)rock=p.mesa>9. || p.fin>2.?Rock::sandstone:ravine>.44?Rock::clay:Rock::sand;
    else if(massif>88. || p.tor>1.)rock=Rock::granite;
    else if(massif>47. || p.gully>2.)rock=Rock::gravel;
    // An inset gravel wash follows a downhill grade. Benches run across
    // tile boundaries. This formation carries no implicit surface water.
    if(river<78.) {
        double cut=broad-18.+3.*ease(4.,13.,river)+7.*ease(16.,25.,river)
                       +5.*ease(36.,47.,river)+field*ease(4.,26.,river)*2.;
        h=std::lerp(cut,h,ease(38.,78.,river));
        if(river<47.)name=L::wash;
        if(river<10. || (river>22. && river<34.))rock=Rock::gravel;
        else if(river<22.)rock=Rock::sand;
    }
    double basin=std::max(std::abs(x-1088.),std::abs(z-1152.));
    if(basin<140.) {
        // A rounded, irregular transition meets the meadow outside
        // the protected survey. Taper back before the western wash.
        double apron=basin;
        if(!raw) {
            double v=std::min(std::abs(x-1088.),std::abs(z-1152.));
            apron+=std::max(0.,v-.4*basin)*.34+4.*(1.+field);
            apron=std::max(apron,140.*ease(43.,12.,river));
        }
        h=std::lerp(L::lakeY+12.+.35*rolling,h,ease(raw?96.:92.,140.,apron));
        if(basin<=128.) {
            h=lakeBed(x,z,h,L::lakeY);
            rock=Rock::soil;
            if(x<1216. && z<1280.)name=L::lakes;
        }
    }
    if(regional)regionalRelief(x,z,field,macro,w,p,h,rock,name);
    if(connected)spillway(x,z,field,h,rock,name);
    // A hummocky terminal basin in Reed Hollow. Only the rim is constrained.
    // All sink positions, subcatchments and saddles are measured downstream.
    if(connected && g.organic()) {
        double u=x-1184.,v=z-1468.,r=std::hypot(u+.12*v,v);
        if(r<119.) {
            unsigned s=g.regionSeed();
            double roll=texture(s+23,x,z,24),drift=texture(s+53,x,z,13);
            double rise=ease(40.,55.,r+2*roll+2*drift);
            double floor=86.+2.15*roll+1.19*drift+.43*texture(s+99,x,z,7);
            h=std::lerp(std::lerp(floor,94.+std::abs(3*roll)+drift,rise),h,ease(97.,119.,r));
            if(r<70.){rock=Rock::clay;name=L::marsh;}
        }
    }
    int toEdge=std::min({ix,iz,L::n-1-ix,L::n-1-iz})*L::pitch;
    if(toEdge<148)h=std::lerp(g.relief(x,z),h,ease(0.,148.,toEdge));
    double q=std::round(16.*h);
    valid(q>=INT16_MIN && q<=INT16_MAX);
    return {std::int16_t(q),rock,name};
}
} // namespace

LandscapePlan::LandscapePlan(unsigned seed,Profile profile,unsigned localPercent,std::optional<unsigned> omit)
    :key(seed),raw(profile==Profile::rough),regional(profile==Profile::regional || profile==Profile::connected),
     connected(profile==Profile::connected) {
    valid(localPercent<=100);
    auto place=[&](unsigned addr,Form form,double x,double z,double turn,double a,double b,double h) {
        if(omit==addr || (form>=gully && randomAt(seed,addr,30)*100.>=localPercent))return;
        placements.push_back({addr,form,x,z,std::cos(turn),std::sin(turn),a,b,h});
    };
    // Addresses encode a placement rule and a source station, never
    // the ordinal in the accepted population or a loaded tile number.
    for(unsigned i=0;i<12;++i) {
        double z=515.+i*113.+53.*randomAt(seed,i,8);
        double x=spine(z)+37.*(randomAt(seed,i,9)-.5);
        place(i,peak,x,z,randomAt(seed,i,10)-.5,88.,99.,38.+74.*randomAt(seed,i,11));
        place(32+i,spur,x+103.,z+28.,.22+.34*randomAt(seed,i,12),162.,32.+26.*randomAt(seed,i,13),38.);
    }
    for(unsigned i=0;i<9;++i) {
        double z=563.+i*115.+55.*randomAt(seed,i,17);
        double x=bluff(z)+83.+174.*randomAt(seed,i,18);
        place(64+i,mesa,x,z,-.57+.44*randomAt(seed,i,19),75.+50.*randomAt(seed,i,20),
              68.+37.*randomAt(seed,i,21),42.+51.*randomAt(seed,i,22));
    }
    for(unsigned j=0;j<33;++j)for(unsigned i=0;i<33;++i) {
        unsigned id=128+j*33+i;
        auto r=[&](unsigned lane){return randomAt(seed,id,lane);};
        double x=374.+43.*(i+.83*r(1)),z=442.+43.*(j+.85*r(2));
        if(std::abs(x-thalweg(z))<48. ||
           std::max(std::abs(x-1088.),std::abs(z-1152.))<150.)continue;
        if(x>=bluff(z) && z<1600.) {
            if(r(3)<.44)place(id,fin,x,z,.28+.22*r(4),21.+31.*r(5),8.+7.*r(6),raw?4.+17.*r(7):3.+13.*r(7));
            else if(r(3)<.84)place(id,gully,x,z,-.27+.6*r(4),31.+41.*r(5),8.+15.*r(6),raw?13.+12.*r(7):9.+10.*r(7));
        } else if(std::abs(x-spine(z))<202.) {
            if(r(3)<.5)place(id,gully,x,z,.08+.55*r(4),32.+45.*r(5),9.+22.*r(6),raw?13.+26.*r(7):8.+20.*r(7));
            else if(r(3)<.71)place(id,tor,x,z,r(4),12.+17.*r(5),9.+11.*r(6),5.+14.*r(7));
        } else if(r(3)<.09)place(id,hollow,x,z,r(4),22.+11.*r(5),18.+9.*r(6),2.+2.*r(7));
        else if(r(3)<.28)place(id,knoll,x,z,r(4),31.+42.*r(5),20.+28.*r(6),4.+9.*r(7));
        else if(r(3)<.34)place(id,tor,x,z,r(4),14.+10.*r(5),8.+10.*r(6),3.+8.*r(7));
    }
    if(!regional)return;
    // Use independent address ranges so previous candidates retain
    // their identity when new local families are added.
    constexpr double north=1.5707963267948966;
    for(unsigned n=0;n<12;++n) {
        unsigned id=2048+n;
        auto r=[&](unsigned lane){return randomAt(seed,id,lane);};
        double x=1138.+(n%4<2?-1.:1.)*(50.+44.*(n%2)+13.*r(1));
        place(id,drumlin,x,596.+n/4*89.+27.*r(2),north+.19*r(3)-.10,
              44.+25.*r(4),20.+11.*r(5),9.+12.*r(6));
    }
    for(unsigned n=0;n<5;++n) {
        unsigned id=2112+n;
        auto r=[&](unsigned lane){return randomAt(seed,id,lane);};
        place(id,kettle,1060.+n*38.+9.*r(1),822.+33.*r(2),r(3),14.+9.*r(4),12.+11.*r(5),2.+6.*r(6));
    }
    for(unsigned n=0;n<28;++n) {
        unsigned id=2176+n;
        auto r=[&](unsigned lane){return randomAt(seed,id,lane);};
        double angle=6.283185307179586*r(1),radius=.12+std::sqrt(r(2))*.50;
        place(id,hummock,1184.+158.*radius*std::cos(angle),1468.+119.*radius*std::sin(angle),
              -.23+r(3)*.65,9.+11.*r(4),7.+8.*r(5),.95+1.35*r(6));
    }
    for(unsigned n=0;n<7;++n) {
        unsigned id=2240+n;
        auto r=[&](unsigned lane){return randomAt(seed,id,lane);};
        if(connected)place(id,dune,1453.+n*43.+12.*r(1),1593.+r(2)*97.,-north-.32+.46*r(3),
              59.+56.*r(4),23.+17.*r(5),8.+12.*r(6));
        else place(id,dune,1455.+n*43.+6.*r(1),1632.+r(2)*24.,-north-.12+.11*r(3),
              107.+24.*r(4),25.+3.*r(5),9.+7.*r(6));
    }
}

LandscapePlan::Tile LandscapePlan::generate(const spatial::Geology &g,int tx,int tz,bool cull) const {
    valid(key==g.seed() && tx>=0 && tx<L::across && tz>=0 && tz<L::across);
    std::vector<Feature> local;
    if(cull) {
        constexpr double half=L::pitch*L::tile*.5;
        double x=L::x0+(tx*2+1)*half,z=L::z0+(tz*2+1)*half;
        for(auto &f:placements) {
            double a=std::abs(f.ca),b=std::abs(f.sa);
            if(std::abs(f.x-x)<=half+a*f.rx+b*f.rz && std::abs(f.z-z)<=half+a*f.rz+b*f.rx)
                local.push_back(f);
        }
    }
    Tile result;
    for(int j=0;j<=L::tile;++j)for(int i=0;i<=L::tile;++i)
        result[j*(L::tile+1)+i]=sample(g,tx*L::tile+i,tz*L::tile+j,cull?local:placements,raw,regional,connected);
    return result;
}

Landscape::Landscape(const spatial::Geology &g,bool regional,bool connected,Recipe recipe)
    :Landscape(g,LandscapePlan(g.seed(),connected?P::Profile::connected:regional?P::accepted:P::Profile::tempered)) {
    valid(!connected || regional);
    if(recipe!=Recipe::authored) {
        valid(connected && g.organic());
        shape(g.regionSeed(),recipe==Recipe::wild?Recipe::rugged:recipe);
        if(recipe==Recipe::wild)LandformBlueprint{}.compose(*this,g.regionSeed());
        if(g.riverlands()) {
            // Join the south-east tributary across the metre / triangle seam.
            // Its head ends before the independent tarn and marsh surveys.
            spatial::Riverlands river{g.regionSeed()};
            for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
                double x=x0+i*pitch,z=z0+j*pitch;
                using namespace spatial::geology_detail;
                // Retain full relief at the measured stations, with broad
                // sloping aprons into the surrounding grassland.
                auto p=river.at(x,z);
                double shift=noise(x,z,176,river.seed+241)*62.;
                auto patch=[&](double u,double v,double rx,double rz) {
                    double d=std::hypot((x-u)/rx,(z-v)/rz);
                    return 1.-ramp(.64,1.32,d+shift*.002);
                };
                double high=std::max({patch(796,965,355,430),patch(1100,1130,339,310),
                                     patch(1130,1480,339,282)});
                double rim=std::min({x-x0,x0+edge-x,z-z0,z0+edge-z});
                double local=std::max({patch(1430,828,346,360),patch(683,873,330,517),
                                       patch(1000,651,248,351),patch(1510,1450,334,501)});
                double amount=std::max(high,.58*local+.14)*ramp(0.,191.,rim);
                if((x>=812 && x<=1024 && z>=899 && z<=1058) || wetStation(i,j) ||
                   (x>=1116 && x<=1252 && z>=1400 && z<=1536))amount=1.;
                amount*=ramp(18.,136.,p.bank());
                auto &s=data[j*n+i];
                if(amount<1.) {
                    double y=g.relief(x,z);
                    s.elevation=std::int16_t(std::round(std::lerp(16.*y,double(s.elevation),amount)));
                }
                if(p.bank()<8)s.cover=Rock::gravel;
            }
        }
    }
}
Landscape::Landscape(const spatial::Geology &g,const LandscapePlan &plan):data(count) {
    for(int j=0;j<across;++j)for(int i=0;i<across;++i) {
        auto patch=plan.generate(g,i,j);
        for(int k=0;k<=tile;++k)
            std::copy_n(patch.begin()+k*(tile+1),tile+1,data.begin()+(j*tile+k)*n+i*tile);
    }
}
const Landscape::Station &Landscape::station(int i,int j) const {
    valid(i>=0 && i<n && j>=0 && j<n);
    return data[j*n+i];
}
std::uint32_t Landscape::cacheWord(int i,int j) const {
    static_assert(regionCount<=15 && unsigned(Rock::unknown)<=16);
    auto s=station(i,j);
    bool wet=wetStation(i,j);
    valid(!wet || s.province==lakes);
    return std::uint16_t(s.elevation) | (unsigned(s.cover)<<16) | (wet?0u:unsigned(s.province)<<20);
}
Landscape Landscape::readmit(std::span<const std::uint32_t> words) {
    valid(words.size()==count);
    Landscape out;
    out.data.resize(count);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        auto word=words[j*n+i];
        auto label=wetStation(i,j)?lakes:Province((word>>20)&15);
        auto cover=Rock((word>>16)&15);
        valid(label<regionCount && cover>Rock::air && cover<=Rock::granite);
        out.data[j*n+i]={std::int16_t(word),cover,label};
    }
    return out;
}
const char *Landscape::regionName(double x,double z) const {
    if(!(x>=x0 && x<=x0+edge && z>=z0 && z<=z0+edge))return "";
    auto label=station(int((x-x0)/pitch),int((z-z0)/pitch)).province;
    return label<std::size(regionNames)?regionNames[label]:wildNames[label-std::size(regionNames)];
}
} // namespace formations
