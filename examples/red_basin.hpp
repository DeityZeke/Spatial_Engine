#pragma once
#include "strata_site.hpp"

namespace formations {
namespace basin_detail {
using causeway_detail::ease;
using causeway_detail::square;

// Coordinates in the district frame, in metres. These are dimensioned
// authoring profiles. Once sampled, only the shared Strata faces survive.
struct Knob {
    double x,z,radius,rise,skew;

    // Three pairs of faces. A displaced diagonal breaks one top corner,
    // while the lower section spreads into a wider foot of broken stone.
    struct Slopes {double wall,skirt;};
    Slopes slopes(double u,double v) const {
        double b=v-z,a=u-x+skew*b;
        double r=std::max({std::abs(a),std::abs(.55*a+.88*b),std::abs(.58*a-.81*b)});
        if(r>radius+3)return {};
        double crown=rise-.13*b+skew*a-1.4*ease(.53,1.11,(a-.43*b)/radius);
        double shoulder=radius-r;
        return {crown*ease(-1.22,.86,shoulder)-.82*ease(.49,1.,r/radius),
                .31*rise*ease(-3.,.3,shoulder)};
    }
    double buttress(double u,double v) const {
        auto [wall,skirt]=slopes(u,v);
        return std::max(skirt,wall);
    }

    double fragment(double u,double v) const {
        double b=(v-z)/radius,a=(u-x)/radius+skew*b;
        double r=std::max({std::abs(b),std::abs(a),.73*std::abs(a-b),.68*std::abs(a+b)});
        return rise*std::min(1.4*std::max(0.,1.-r),.83+.19*a-.11*b);
    }
};

// Repeated beds give each outcrop a low, weathered skirt followed by
// steep steps and narrow benches. The two breaks cut across the terraces.
struct Mesa {
    double x,z,rx,rz,height,skew;
    static constexpr double halfBreak=1.94,halfBranch=2.61;
    double fracture(double v,bool branch=false) const {
        double b=v-z;
        return x-skew*b-.37*b-.6*std::sin(.23*b)+(branch?.31*b+4.:-3.);
    }
    double top(double u,double v) const {
        double b=v-z,a=u-x+skew*b;
        double r=std::hypot(a/rx,b/rz);
        if(r>=1.34)return 0;
        double f=a+.37*b+.6*std::sin(.23*b);
        double s=1.-r+.069*std::sin(a*.48+b*.24)+.033*std::cos(.82*b-.11*a);
        double ledge=.27*ease(-.32,.09,s)+.22*ease(.04,.16,s)+
                     .29*ease(.17,.315,s)+.22*ease(.38,.52,s);
        double notch=std::max(0.,1.-std::abs(f+3.)/halfBreak)+
                 .52*std::max(0.,1.-std::abs(f-.31*b-4.)/halfBranch);
        return ledge*(height+.145*a-.071*b-.24*height*notch);
    }
};

inline constexpr Mesa eastMesa{30,-24,14.4,18.,22.8,.58};

// A curved dune with a short steep lee and a longer windward slope.
inline double dune(double u,double v,double width,double reach,double height) {
    double r=std::abs(u/width);
    double t=(v-3.5*r*r)/reach;
    return height*(1-ease(.13,1.,r))*ease(-1.,.09,t)*(1-ease(.04,.54,t));
}

inline double wash(double x,double z) {
    double bank=std::abs(x-.87*std::sin(z*.24)-.32*std::sin(z*.58));
    double bed=-10.-.021*z+.16*std::sin(.18*z)+.04*std::sin(.81*x+.63*z);
    double hollows=-1.27*ease(29.,37.,z)*(1-ease(37.,44.,z))*(1-ease(1.5,7.,bank));
    return bed+hollows+.29*ease(1.,2.,bank)+.46*ease(1.8,4.,bank)+
           ease(4.,25.,bank)*(2.1+.51*std::sin(.19*x+.4*z)+.33*std::cos(.29*x-.07*z));
}

// The divide runs north to south. At the centre an east-west fault
// exposes two shoulders and cuts a gently sloping approach to each side.
inline double divide(double x,double z) {
    double a=std::abs(x),b=std::abs(z);
    double margin=16.8-a+.78*std::sin(z*.39+.13*x)+.53*std::cos(z*.92);
    double end=21.4-b+.31*x+.7*std::sin(.7*x)+1.1*std::sin(.36*x);
    double edge=std::min({margin,end, .76*(margin+end-5.2)});
    double h=6.*ease(-5.,1.,edge)+8.*ease(-.65,1.5,edge)+
             5.4*ease(1.9,3.4,edge)+4.*ease(4.,5.6,edge);
    double fracture=std::abs(x-.25*z-9.+.39*std::cos(.29*z));
    h+=ease(1.,4.,edge)*(1.1*std::sin(x*.35+z*.21)+.31*std::cos(.76*z)-
                        2.5*(1.-ease(.31,1.37,fracture)));
    return h;
}

// The two feet of the vault terminate on actual X stations. Vary the
// rise and the bank along the wash, keeping their joining line intact.
// A moving zero of the gap would otherwise jump between diagonals.
inline spatial::Strata::Knot vault(double x,double z,double bed,double peak,unsigned group) {
    using spatial::Rock;
    auto station=[](double floor,double soffit,double crest,unsigned surface){
        auto snap=[](double y){return std::round(1024*y)/1024;};
        return spatial::Strata::Knot{snap(floor),snap(soffit),snap(crest),
                                    Rock::sandstone,Rock::sandstone,surface,2};
    };
    constexpr double toe=5.25,mouth=21.5;
    double a=std::abs(x),b=std::abs(z);
    if(a>=9 || b>=29)return station(peak,peak,peak,group);
    double t=std::min(a/toe,1.);
    double shoulder=1.-ease(mouth-3,mouth+3,b);
    double bank=1.62+.31*std::sin(.47*z+.28*x)+.19*std::cos(.75*z-.38*x);
    double floor=bed+shoulder*(.52*ease(.35,.8,t)+bank*square(square(t)));
    double lip=1.-ease(mouth-3,mouth,b);
    if(a>toe || b>mouth) {
        double apron=std::max({lip,ease(toe,9.,a),ease(mouth+3.,29.,b)});
        double outside=std::lerp(floor,peak,apron);
        return station(outside,outside,outside,group);
    }
    double width=5.54+.59*std::sin(z*.32)+.39*std::cos(z*.6);
    double sway=.7*std::sin(.29*z)+.4*std::cos(.72*z);
    double loft=7.23+.4*std::sin(.63*z)+.25*std::cos(.93*x+.3*z);
    double crown=loft*(1.-.46*square(sway/width));
    double bias=.30*std::sin(.4*z)+.43*std::sin(.17*z);
    double bend=.43+.14*std::sin(.32*z+.28*x);
    double height=(crown+(x/toe)*bias)*(1.-bend*square(t)-(1.-bend)*square(square(square(t))));
    double soffit=floor+height;
    double crest=std::max(soffit+.75,peak);
    // A six-sided throat follows the available edges and diagonals.
    // Its upper rim blends into an inclined, rounded erosion profile.
    double u=x-.5,v=z-12.;
    double rim=std::max({std::abs(u)-2.,std::abs(v)-2.5,std::abs(u-v)-3.});
    double r=std::hypot((u+.15*v)/3.57,v/4.29);
    double opening=std::max(ease(0.,1.5,rim)*.14,ease(.80,1.18,r));
    // Give the first supported row a real stone lip. Terminate its
    // last corner on the bank, avoiding a triangle with only a gap at
    // one vertex and only a cap at another. This defines this recipe's
    // boundary. Thin shapes elsewhere remain valid chart contents.
    bool exposed=rim<=0 || lip==0 || (x*z<0 && a==toe && b==mouth-.5);
    double cap=exposed?0:std::max(.375,(crest-soffit)*opening*lip);
    return station(floor,soffit,soffit+cap,1);
}

inline spatial::Strata::Knot relief(double x,double z,bool legacy,double *towerDelta=nullptr) {
    constexpr Knob joints[]{
        {-30,-12,3.35,17.,.07},{-26,-15,2.6,23.,-.14},{-31,-18,3.6,25.,.04},
        {-27,-21,2.7,20.,.11},{-24,-25,2.4,16.,.24},{-21,-20,2.2,12.,-.05},
        {-19,-29,2.6,18.,.14},{-19,-34,2.8,23.,.2},{-17,-38,2.2,9.,-.18},
        {24,19,2.9,15.,.25},{27,17,2.3,22.,.3},{30,15,2.35,20.,.12},
        {30,20,3.4,23.,-.1},{26,25,3.1,18.,-.28},{22,29,2.7,15.,.14},
        {9.,-24.,2.1,15.,-.14}
    };
    constexpr Knob tower{13.,-24.,2.3,12.,.21};
    constexpr Mesa terraces[]{
        {-35,-28,13.7,19.2,26.,-.23},{-27,-34,7.8,14.,15.,.12},
        eastMesa,{20,-18,9.7,9.,12.2,.55},
        {-22,29,14.5,19.,19.,.46},{-16,18,11.,9.,17.,.2},
        {36,23,16.,18.7,27.8,.29},{24,35,13.,9.9,15.,.41}
    };
    constexpr Knob talus[]{
        {-15,-35,2.1,3.3,.16},{-14,-31,1.3,1.9,.28},{-12,-32,1.,.9,-.14},
        {-17,-25,2.4,2.9,-.15},{-18,-22,1.6,1.5,.04},{-7,-25,1.8,3.1,.2},
        {-5,-26,1.2,1.7,-.27},{-4,-28,.8,.85,.17},{6,-29,1.8,1.2,.06},
        {6,-25,1.6,2.7,.18},{4,-24,1.1,1.28,-.13},{17,31,2.,2.5,.18},
        {15,33,1.4,1.7,-.31},{14,30,1.65,1.7,.04},{-9,28,2.3,3.4,.41}
    };
    double bed=wash(x,z);
    double wind=dune(x-25,z+43,20.,14.,5.8)+dune(x-37,z+34,19.,10.,3.6)
               +dune(x+32,z-46,22.,15.,5.3)+dune(x+43,z-35,20.,13.,3.9);
    double rolling=0;
    for(auto &m:terraces)rolling=std::max(rolling,m.top(x,z));
    double columns=0;
    for(auto &p:joints)columns=std::max(columns,p.buttress(x,z));
    double debris=0;
    for(auto &p:talus)debris=std::max(debris,p.fragment(x,z));
    double mass=divide(x,z);
    auto [wall,skirt]=tower.slopes(x,z);
    if(towerDelta) {
        auto snap=[](double y){return std::round(1024*y)/1024;};
        *towerDelta=snap(bed+wall)-snap(bed+std::max({wind,rolling,columns,skirt,debris,mass}));
    }
    columns=std::max(columns,std::max(skirt,wall));
    double rise=std::max({wind,rolling,columns,debris,mass});
    double peak=bed+rise;
    unsigned group=columns>0 && columns==rise?0:debris>0 && debris==rise?4:
                   rise==wind?1:2;
    double a=std::abs(x),b=std::abs(z);
    double shoulder=1.-ease(4.,11.,b);
    if(shoulder>0) {
        // Chisel the divide to a lip above the side trails. Retain the
        // common roof over the lower channel right through the join.
        double walk=-.125-std::max(0.,a-18.)*(.45+.027*std::sin(z*.46));
        double cliff=std::lerp(walk,std::max(10.5,peak),1.-ease(14.,18.,a));
        peak=std::lerp(peak,std::max(cliff,std::min(bed,-.25)),shoulder);
    }
    if(!legacy)return vault(x,z,bed,peak,group);
    // The original recipe signature and edits remain valid in SRV5.
    double width=5.54+.59*std::sin(z*.32)+.39*std::cos(z*.6);
    double arch=std::abs(x-.7*std::sin(.29*z)-.4*std::cos(.72*z))/width;
    double loft=7.23+.4*std::sin(.63*z)+.25*std::cos(.93*x+.3*z);
    double clearance=loft*(1.-.46*square(arch))*(1.-ease(.62,1.,arch));
    double eye=std::hypot((x+.19*(z-12.)-1.05)/3.57,(z-12.)/4.29);
    // Close against a ring of coincident floor and soffit stations
    // before rising to the plateau. A diagonal between a tall outer
    // wall and a void would otherwise make a sliver of air in the wall.
    double bank=(.92*ease(.42,.72,arch)+1.42*ease(.72,.96,arch))*
                ease(3.,9.,peak-bed);
    double floor=std::lerp(bed+bank,peak,ease(1.33,1.58,arch));
    double soffit=std::max(floor,bed+clearance);
    double thickness=std::max(0.,peak-soffit)*ease(.64,1.14,eye);
    // A base interval, an optional air gap and an optional cap. Retain
    // the endpoint of a roof triangle even where its thickness reaches 0.
    double crest=soffit+thickness;
    auto snap=[](double y){return std::round(1024*y)/1024;};
    return {snap(floor),snap(soffit),snap(crest),spatial::Rock::sandstone,
        spatial::Rock::sandstone,clearance>0?1u:group,2};
}
} // namespace basin_detail

// Each eastern break has three hard lines in the original recipe. Follow
// them with existing stations. Each half-metre advance moves the centre
// at most one column west, so a column edge or the opposite diagonal joins
// consecutive samples. Fade the placement back to the fixed apron.
inline void fitEastMesa(spatial::Strata::Layout &l) {
    using namespace basin_detail;
    auto &w=l.warp;
    auto index=[](const auto &axis,double value) {
        auto it=std::lower_bound(axis.begin(),axis.end(),value);
        spatial::records::valid(it!=axis.end() && *it==value);
        return unsigned(it-axis.begin());
    };
    w.x=index(l.x,-96.+18);
    w.z=index(l.z,672.-33);
    w.width=index(l.x,-96.+43)-w.x+1;
    w.reverse=true;
    auto height=index(l.z,672.-14.5)-w.z+1;
    w.positions.reserve(w.width*height);
    w.diagonals.reserve(w.width*height);
    for(unsigned j=w.z;j<w.z+height;++j) {
        double z=l.z[j]-672.;
        // The notches converge near the south end. Give the deeper
        // fracture ownership of any shared shoulder station.
        double centre=eastMesa.fracture(z),branch=eastMesa.fracture(z,true);
        double primary=ease(-33.5,-32.,z)*(1.-ease(-19.,-17.5,z));
        double secondary=ease(-33.5,-31.5,z)*(1.-ease(-15.5,-14.,z));
        for(unsigned i=w.x;i<w.x+w.width;++i) {
            double x=l.x[i]+96.,fit=x;
            bool reverse=false;
            auto align=[&](double line,double halfWidth,double fade) {
                if(!fade)return;
                // Snap each shoulder independently. Sharing a rounded
                // centre index would stretch one neighbouring cell by
                // nearly a metre on the wider fracture.
                double left=std::round(line-halfWidth),right=std::round(line+halfWidth);
                double middle=std::round(line);
                reverse|=x>=left-1 && x<right;
                if(x>=left && x<=right) {
                    double span=x<middle?middle-left:right-middle;
                    fit=std::lerp(x,line+halfWidth*(x-middle)/span,fade);
                }
            };
            align(branch,Mesa::halfBranch,secondary);
            align(centre,Mesa::halfBreak,primary);
            fit=std::round(1024.*fit)/1024.;
            w.positions.push_back(fit-96.);
            w.diagonals.push_back(reverse);
            if(fit!=x)l.nodes[j*l.x.size()+i]=relief(fit,z,false);
        }
    }
}

// Retain the two competing slopes only at endpoints of crossing
// edges. Everywhere else the station height alone is sufficient.
inline void joinTower(spatial::Strata::Layout &l) {
    unsigned nx=unsigned(l.x.size());
    auto range=[](auto &axis,double a,double b) {
        return std::pair{unsigned(std::lower_bound(axis.begin(),axis.end(),a)-axis.begin()),
                         unsigned(std::upper_bound(axis.begin(),axis.end(),b)-axis.begin())};
    };
    auto [x0,x1]=range(l.x,-96+9,-96+17);
    auto [z0,z1]=range(l.z,672-29,672-20);
    unsigned width=x1-x0;
    std::vector<double> d(width*(z1-z0));
    for(unsigned j=z0;j<z1;++j)for(unsigned i=x0;i<x1;++i)
        basin_detail::relief(l.x[i]+96,l.z[j]-672,false,&d[(j-z0)*width+i-x0]);
    for(unsigned j=z0;j<z1;++j)for(unsigned i=x0;i<x1;++i) {
        unsigned k=(j-z0)*width+i-x0;
        if(d[k]==0.)continue;
        bool crossing=(i>x0 && d[k]*d[k-1]<0) || (i+1<x1 && d[k]*d[k+1]<0) ||
            (j>z0 && (d[k]*d[k-width]<0 || (i>x0 && d[k]*d[k-width-1]<0))) ||
            (j+1<z1 && (d[k]*d[k+width]<0 || (i+1<x1 && d[k]*d[k+width+1]<0)));
        if(crossing)l.folds.push_back({j*nx+i,d[k]});
    }
    l.localFolds=true;
}

inline spatial::Strata::Layout redBasin(const spatial::Geology &g,unsigned region,bool legacy=false) {
    spatial::records::valid(region<2);
    spatial::Strata::Layout layout;
    layout.bottom=-18;
    layout.openZ=region?1:2;
    // Match every station on the original stone-gates rim. Outside it,
    // widen sampling in the soft apron and refine the rock formations.
    for(int i=-64;i<=64;++i)if(std::abs(i)<=46 || i%2==0)layout.x.push_back(-96.+i);
    for(double x:{-16.5,-14.5,-13.25,-11.5,-10.5,-7.5,-6.5,-5.5,-5.25,
            -4.75,-4.5,-4.25,-3.75,-3.5,-3.25,-2.5,-1.5,-.5,.5,1.5,2.5,3.5,3.75,4.25,4.5,
            4.75,5.25,5.5,6.5,7.5,8.5,9.5,10.5,11.5,12.5,13.5,14.5,15.5,17.5})
        layout.x.push_back(-96.+x);
    std::sort(layout.x.begin(),layout.x.end());
    for(int k=-64;k<=0;++k) {
        int z=k+64*int(region);
        layout.z.push_back(672.+z);
        if(k<0 && z>=-34 && z<34)layout.z.push_back(672.5+z);
    }
    layout.nodes.reserve(layout.x.size()*layout.z.size());
    for(double z:layout.z)for(double x:layout.x) {
        auto k=basin_detail::relief(x+96,z-672,legacy);
        double rim=std::max(std::abs(x+96),std::abs(z-672));
        if(rim>45) {
            double y=0;
            for(double a:{-.5,.5})for(double b:{-.5,.5})y+=.25*g.relief(x+a,z+b);
            double h=std::lerp(k.ground,y,basin_detail::ease(45.,64.,rim));
            k.ground=k.soffit=k.crest=rim==64?y:std::round(h*1024.)/1024.;
        }
        layout.nodes.push_back(k);
    }
    // Zero thickness above a void can mark the lip of an adjacent
    // aperture. Drop redundant markers farther out in the open wash.
    auto nx=layout.x.size();
    auto roof=[&](size_t i){auto &k=layout.nodes[i];return k.crest>k.soffit;};
    for(size_t i=nx+1;i+nx+1<layout.nodes.size();++i) {
        auto &k=layout.nodes[i];
        if(k.ground<k.soffit && k.soffit==k.crest &&
           !roof(i-1) && !roof(i+1) && !roof(i-nx) && !roof(i+nx) &&
           !roof(i-nx-1) && !roof(i+nx+1))
            k.soffit=k.crest=k.ground;
    }
    return layout;
}
} // namespace formations
