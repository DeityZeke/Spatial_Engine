#include "landscape.hpp"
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
    void include(const P::Feature &p,double x,double z,double weather,bool raw) {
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
        default: valid(false);
        }
    }
};

L::Station sample(const spatial::Geology &g,int ix,int iz,std::span<const P::Feature> features,bool raw) {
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
    for(auto &f:features)p.include(f,x,z,w,raw);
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
    int toEdge=std::min({ix,iz,L::n-1-ix,L::n-1-iz})*L::pitch;
    if(toEdge<148)h=std::lerp(g.relief(x,z),h,ease(0.,148.,toEdge));
    double q=std::round(16.*h);
    valid(q>=INT16_MIN && q<=INT16_MAX);
    return {std::int16_t(q),rock,name};
}
} // namespace

LandscapePlan::LandscapePlan(unsigned seed,Profile profile,unsigned localPercent,std::optional<unsigned> omit):key(seed),raw(profile==Profile::rough) {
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
        result[j*(L::tile+1)+i]=sample(g,tx*L::tile+i,tz*L::tile+j,cull?local:placements,raw);
    return result;
}

Landscape::Landscape(const spatial::Geology &g):Landscape(g,LandscapePlan(g.seed())) {}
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
const char *Landscape::regionName(double x,double z) const {
    if(!(x>=x0 && x<=x0+edge && z>=z0 && z<=z0+edge))return "";
    return regionNames[station(int((x-x0)/pitch),int((z-z0)/pitch)).province];
}
} // namespace formations
