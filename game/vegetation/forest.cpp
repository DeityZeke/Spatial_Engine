#include "forest.hpp"
#include "orchard.hpp"
#include <chrono>
#include "cold_jobs.hpp"
#include "land_skin.hpp"
#include "facet.hpp"
#include "riverlands.hpp"
#include "geology_noise.hpp"
#include "cell_shapes.hpp"
#include "../../examples/sculpt.hpp"
#include <bit>
#include <numbers>

namespace clearing::forest {
using namespace spatial::geology_detail;
using spatial::records::valid;
namespace {
using Words=std::vector<Word>;
constexpr double tau=2*std::numbers::pi;
constexpr int side=width/brick,rows=height/brick;
Word real(double x){return std::bit_cast<Word>(float(x));}
struct Random {
    unsigned state;
    double operator()(){return double(mix(state+=0x9e3779b9u)>>8)/16777216.;}
};
Vec radial(double angle,double r,double y){return {r*std::cos(angle),y,r*std::sin(angle)};}

// Author continuous tapered limbs, buttresses and overlapping sprays in
// local space first. One field unit is 1/16 m before the instance transform.
struct Spray { Vec centre, radius; unsigned hue; };
struct Tree {
    std::vector<sculpt::Limb> limbs;
    std::vector<Spray> leaves;
    Random rng;
    std::array<Vec,11> tips{};
    unsigned quarters;
    bool legacy;
    // Capture sockets at the point the generator selects an axis. Ordinary
    // production preparation does not allocate or depend on this ledger.
    struct Link {unsigned parent;double at;bool leader;};
    std::vector<Link> links;
    std::vector<unsigned> buds;
    bool trace=false;
    unsigned limb(Vec a,Vec b,double r,double end,unsigned parent=0,double at=1.,bool trunk=false) {
        if(trace)links.push_back({parent,at,trunk});
        limbs.push_back({a,b,r,end});
        return unsigned(limbs.size());
    }
    void tuft(Vec p,Vec r,bool keep=true) {
        unsigned hue=unsigned(20+rng()*197);
        if(trace && keep)buds.push_back(unsigned(limbs.size()));
        if(keep)leaves.push_back({p,r,hue});
    }
    // Keep whole terminal forks. Consume the same random sequence at all
    // densities so thinning one bough never moves the next bough or root.
    bool retained(int group) const {return legacy || unsigned(group%4)<quarters;}
    void plume(Vec p,double radius,double rise) {
        auto stem=unsigned(limbs.size());
        tuft(p,{radius*.73,rise*.82,radius*.66},legacy);
        for(int j=0;j<12;++j) {
            double a=rng()*tau;
            Vec q=p+radial(a,radius*(.33+.56*rng()),rise*(rng()-.42));
            double w=radius*(.26+.31*rng());
            Vec r{w,rise*(.28+.38*rng()),w*(.6+.6*rng())};
            if(retained(j) && !legacy)limb(p,q,.85,.43,stem);
            auto tip=unsigned(limbs.size());
            tuft(q,legacy?r:Vec{r.x*.85,r.y*.74,r.z*.85},retained(j));
            for(int i=0;i<3;++i) {
                Vec bud=q+radial(a+i,w*.88,rise*(rng()-.5)*.65);
                if(retained(j) && !legacy)limb(q,bud,.44,.28,tip);
                tuft(bud,{w*.4,rise*.23,w*.4},retained(j));
            }
        }
    }
    explicit Tree(Species kind,Crown crown=Crown::selected,unsigned variation=0,bool record=false):rng{123464u+101u*kind+variation},
            quarters(unsigned(crown)),legacy(crown==Crown::legacy),trace(record) {
        if(crown==Crown::selected) {
            // The ash loses the upper tiers at half density. Keep more
            // forks on the narrow redwood and flat acacia crown as well.
            constexpr unsigned density[types]={2,3,3,2,2,2,2,3};
            quarters=density[kind];
        }
        Vec foot{80,12,80};
        if(kind==scree){
            for(int i=0;i<13;i++){
                auto p=foot+radial(tau*rng(),i?45*rng():0.,-2.);
                double w=i?6+16*rng():34;
                limb(p,p+Vec{5,6,4},w*.42,w*.29);
                for(int j=0;j<4;j++)
                    tuft(p+radial(j*1.57,w*.27,w*(.13+.2*rng())),{w*.86,w*(.45+rng()*.52),w*.69});
            }
            return;
        }
        if(kind==heather){
            for(int i=0;i<46;++i){
                double a=tau*rng(),h=20+51*rng();
                auto p=foot+radial(a,31*rng(),-10);
                auto b=p+radial(a,7+rng()*14,h);
                limb(p,b,2.,.9);
                for(int j=0;j<8;j++) {
                    auto q=p+(b-p)*(.23+j*.1)+radial(a+j*2.4,4.,0);
                    tuft(q,{5.7,3.9,5.7});
                }
                if(i%3==0) {
                    tuft(b+Vec{0,4,0},{5,7,5});
                    leaves.back().hue=252;
                }
            }
            return;
        }
        // The original survey seeded the high willow spray first. Keep
        // that sequence, then attach it when the leader is grown.
        Vec leader=foot+Vec{3,139,0};
        if(kind==willow)plume(leader,19,15);
        auto leaderTwigs=limbs.size();
        if(kind==reed) {
            for(int i=0;i<95;++i) {
                double a=rng()*tau,h=44+rng()*97;
                auto p=foot+radial(a,rng()*28,-10),b=p+radial(a,5+rng()*14,h*.68);
                auto c=b+radial(a,4+rng()*20,h*.32);
                limb(p,b,2.4,1.65);limb(b,c,1.65,.58);
                if(i%4==0)tuft(c,{2.3,8,2.3});
            }
            return;
        }
        bool evergreen=kind==pine || kind==fir || kind==redwood;
        double radius=kind==redwood?9.8:kind==oak?8.:kind==birch?3.4:kind==ash?4.3:5.9;
        double tall=evergreen?191:kind==acacia?89:kind==oak || kind==willow?114:kind==ash?146:153;
        // Each buttress disappears below the ground independently.
        for(int i=0;i<11;++i) {
            double a=i*2.4+.35*rng();
            auto b=foot+radial(a,radius*1.28,2+rng()*3);
            limb(foot+Vec{0,radius*(1.4+rng()),0},b,radius*.62,radius*.49);
            tips[i]=radial(a+.15,radius*(2.3+2.*rng()),-6);
            limb(b,foot+tips[i],radius*.49,1.2);
        }
        Vec p=foot+Vec{0,-11,0};
        unsigned trunk=0;
        int count=evergreen?29:13;
        for(int i=0;i<count;++i) {
            double f=double(i+1)/count,g=double(i)/count;
            double lean=evergreen?1.8:kind==oak?4.:7.;
            auto q=foot+Vec{lean*(std::sin(f*5)+.45*rng()),f*tall,lean*(std::cos(f*6)-1)};
            auto girth=[&](double t){return .8+radius*(1-t*.97)*(1+.55*std::exp(-18*t));};
            trunk=limb(p,q,girth(g),girth(f),trunk,trunk?1.:0.,true);
            p=q;
            if(evergreen) {
                if(f<(kind==redwood?.42:kind==fir?.12:.24))continue;
                if(i%4==2 && f<.92)continue;
                for(int k=0;k<4;++k) {
                    double a=(i*4+k)*2.39996+rng()*.55;
                    double r=(kind==redwood?35:kind==pine?59:52)*(.96-.84*f)*(.74+.52*rng());
                    Vec mid=p+radial(a,r*.54,-r*.22),end=p+radial(a,r,kind==pine?-r*.19:-r*.46);
                    auto arm=limb(p,mid,1.8,1.15,trunk);
                    auto tail=limb(mid,end,1.15,.63,arm);
                    for(int j=0;j<8;++j) {
                        double fraction=.18+.81*rng(),w=(2.5+.156*r)*(1.27-.64*fraction);
                        auto base=fraction<.54?p+(mid-p)*(fraction/.54):mid+(end-mid)*((fraction-.54)/.46);
                        auto centre=(legacy?p+(end-p)*fraction:base)+radial(a+1.57,(rng()-.5)*w*1.6,-3+rng()*5);
                        if(retained(j) && !legacy)limb(base,centre,.66,.44,
                            fraction<.54?arm:tail,fraction<.54?fraction/.54:(fraction-.54)/.46);
                        double span=legacy?w:w*.86;
                        tuft(centre,{span,span*(kind==fir?.81:.55),span},retained(j));
                        auto bud=centre+radial(a,w,rng()*5);
                        if(retained(j) && !legacy)limb(centre,bud,.44,.29,unsigned(limbs.size()));
                        tuft(bud,{w*.46,w*.74,w*.46},retained(j));
                    }
                }
            } else if(f>.28) {
                double a=i*2.4+.42*rng();
                double span=(kind==birch?29:kind==ash?42:56)*(1.-.55*f)*(.87+.32*rng());
                double lift=kind==acacia?19:kind==willow?36:kind==ash?47:33;
                auto elbow=p+radial(a-.27,span*.45,lift*.42);
                auto fork=elbow+radial(a+.21,span*.33,lift*.25);
                auto arm=limb(p,elbow,radius*.57,radius*.41,trunk);
                auto joint=limb(elbow,fork,radius*.42,2.1,arm);
                for(int j=-1;j<=1;++j) {
                    auto b=fork+radial(a+j*.94,span*(.42+.15*rng()),lift*(.18+.33*rng()));
                    limb(fork,b,2.1,.82,joint);
                    double w=kind==birch?10:kind==ash?12:15;
                    plume(b,w,kind==acacia?6:kind==birch?16:12);
                    if(kind==willow)for(int h=0;h<7;++h) {
                        double theta=rng()*tau,drop=13+rng()*std::min(b.y-29.,65.);
                        auto start=b+radial(theta,w*.66,2.);
                        double sweep=(rng()-.5)*10.;
                        auto previous=b;
                        for(int k=0;k<8;++k) {
                            double u=k*.125;
                            double radius=(2.8-1.96*u)*(.74+rng()*.47);
                            auto point=start+radial(theta+u*.61,7*std::sin(u*2.8),-u*drop)+Vec{sweep*u,0,4*u*u};
                            if(retained(h) && !legacy)limb(previous,point,.61-.24*u,.58-.24*u);
                            previous=point;
                            tuft(point,{radius,drop*(.125-u*.05),radius},retained(h));
                        }
                    }
                }
            }
        }
        if(kind==willow && !legacy) {
            limb(p,leader,.95,.69);
            // Bark inspection and root placement expect buttresses first.
            std::rotate(limbs.begin(),limbs.begin()+leaderTwigs,limbs.end());
        }
    }
};

struct Field {
    std::vector<float> distance=std::vector<float>(volume,1000.f);
    std::vector<uint8_t> colour=std::vector<uint8_t>(volume);
    // Independent reference at the projected cell-centre rays. Maximize
    // coverage along the discarded dimension before any 3D sampling.
    using Views=std::array<std::vector<bool>,3>;
    Views source;
    Words cuts;
    // Rotate the shared horizontal cut to the gradient of the closest
    // sculpted primitive, then shift it within this cell. Zero means full.
    static Word cut(Vec n,double depth,unsigned pigment) {
        auto component=[](double a){return Word(std::round(a*31.5+31.5));};
        Word bits=component(n.x)|(component(n.y)<<6)|(component(n.z)<<12)|(pigment<<18);
        spatial::cellPlanes(1,[&](Vec up,double h){
            double r=(depth+h)/up.y;
            double span=.5*(std::abs(n.x)+std::abs(n.y)+std::abs(n.z));
            if(r<=-span)bits=0;
            else if(r<span)bits|=Word(std::clamp(std::round(32+36*r),1.,63.))<<26;
        });
        return bits;
    }
    static int index(int x,int y,int z){return x+width*(z+width*y);}
    explicit Field(const Tree &tree,bool qualify,bool sculpted) {
        if(sculpted)cuts.resize(volume);
        if(qualify)for(auto &v:source)v.resize(height*height);
        auto stamp=[&](Vec a,Vec b,Vec extent,unsigned hue,auto sdf) {
            int lo[3],hi[3];
            for(int k=0;k<3;++k) {
                lo[k]=std::max(0,int(std::min(a[k],b[k])-extent[k]-1));
                hi[k]=std::min(k==1?height:width,int(std::max(a[k],b[k])+extent[k]+2));
            }
            for(int y=lo[1];y<hi[1];++y)for(int z=lo[2];z<hi[2];++z)for(int x=lo[0];x<hi[0];++x) {
                auto i=index(x,y,z);
                Vec p{x+.5,y+.5,z+.5};
                double d=sdf(p,-1);
                unsigned pigment=hue;
                if(sculpted) {
                    if(d>.9 || distance[i]<-.9)continue;
                    // The centre of a woody shoot stays wood even inside a
                    // porous bud. Keep the union's deeper cut for coverage.
                    if(!tree.legacy && distance[i]<0. && !colour[i])pigment=0;
                    Vec n{0,1,0};
                    if(d>-.9) {
                        // Mean second-order remainder across a unit cell.
                        // This limits the extra silhouette a tangent plane
                        // would leave around thin twigs and drooping sprays.
                        double curvature=0;
                        auto diff=[&](Vec step){
                            double a=sdf(p+step,-1),b=sdf(p-step,-1);
                            curvature+=(a+b-2*d)*16;
                            return (a-b)*2;
                        };
                        n={diff({.25,0,0}),diff({0,.25,0}),diff({0,0,.25})};
                        double length=std::sqrt(dot(n,n));
                        if(length>1.e-8){d=d/length+std::clamp(curvature/(24*length),-.06,.10);n=n*(1./length);}
                        else n={0,1,0};
                    }
                    if(d>=distance[i])continue;
                    Word word=cut(n,-d,pigment);
                    if(!word)continue;
                    cuts[i]=word;
                }
                if(d<distance[i]){distance[i]=float(d);colour[i]=uint8_t(pigment);}
            }
            if(qualify)for(int k=0;k<3;++k) {
                int u=(k+1)%3,v=(k+2)%3;
                for(int j=lo[v];j<hi[v];++j)for(int i=lo[u];i<hi[u];++i) {
                    Vec p=k==0?Vec{0,i+.5,j+.5}:k==1?Vec{j+.5,0,i+.5}:Vec{i+.5,j+.5,0};
                    if(sdf(p,k)<=0)source[k][i+height*j]=true;
                }
            }
        };
        for(auto &l:tree.limbs) {
            double r=std::max(l.r,l.s);
            stamp(l.a,l.b,Vec{r,r,r},0,[&](Vec p,int axis) {
                if(axis<0)return l.distance(p);
                auto v=l.b-l.a,w=p-l.a;
                double s=dot(v,v)-v[axis]*v[axis];
                double t=s>0?std::clamp((dot(v,w)-w[axis]*v[axis])/s,0.,1.):double(l.s>l.r);
                auto q=w-v*t;
                return std::sqrt(std::max(0.,dot(q,q)-q[axis]*q[axis]))-std::lerp(l.r,l.s,t);
            });
        }
        for(auto &l:tree.leaves) {
            Vec r=l.radius;
            stamp(l.centre,l.centre,r,l.hue,[&](Vec p,int axis) {
                auto v=p-l.centre;
                double t=(axis==0?0:sq(v.x/r.x))+(axis==1?0:sq(v.y/r.y))+(axis==2?0:sq(v.z/r.z));
                return (std::sqrt(t)-1.)*std::min({r.x,r.y,r.z});
            });
        }
    }
    void pack(Words &out,Specimen &s,bool qualify) const {
        Views projected;
        if(qualify)for(auto &v:projected)v.resize(height*height);
        size_t base=out.size();
        out.resize(base+side*side*rows);
        for(int by=0;by<rows;++by)for(int bz=0;bz<side;++bz)for(int bx=0;bx<side;++bx) {
            size_t start=out.size();
            for(int y=by*8;y<by*8+8;++y)for(int z=bz*8;z<bz*8+8;++z)for(int x=bx*8;x<bx*8+8;++x) {
                int i=index(x,y,z);
                if(cuts.empty()?distance[i]>0:!cuts[i])continue;
                int dx=std::max(80-x,x+1-80),dz=std::max(80-z,z+1-80);
                s.radius2=std::max(s.radius2,dx*dx+dz*dz);
                s.halfWidth=std::max({s.halfWidth,dx,dz});
                s.top=std::max(s.top,y+1);
                if(start==out.size()) {
                    ++s.blocks;
                    out[base+bx+side*(bz+side*by)]=unsigned(start);
                    out.resize(start+512);
                }
                if(colour[i])++s.leaves;else ++s.wood;
                auto &cell=out[start+(x&7)+8*(z&7)+64*(y&7)];
                if(!cuts.empty()) {
                    cell=cuts[i];
                    int code=int(cell>>26);
                    s.shaped+=code!=0;
                    if(qualify) {
                        Vec n{double(cell&63)-31.5,double((cell>>6)&63)-31.5,double((cell>>12)&63)-31.5};
                        double r=(code-32)*std::sqrt(dot(n,n))/36;
                        int uv[]={y+height*z,z+height*x,x+height*y};
                        for(int k=0;k<3;++k)if(!code || r>=-.5*std::abs(n[k]))projected[k][uv[k]]=true;
                    }
                    continue;
                }
                if(qualify) {
                    projected[0][y+height*z]=projected[1][z+height*x]=projected[2][x+height*y]=true;
                }
                auto derivative=[&](int p,int extent,int stride) {
                    return distance[i+(p+1<extent?stride:0)]-distance[i-(p>0?stride:0)];
                };
                Vec n{derivative(x,width,1),derivative(y,height,width*width),derivative(z,width,width)};
                n=n*(1./std::sqrt(dot(n,n)+1.e-12));
                // Shape 6 is the rounded corner. Reflect toward the exposed octant.
                bool edge=distance[i]>-.49;
                s.shaped+=edge;
                auto channel=[](double a){return unsigned(std::round(a*63.5+63.5));};
                cell=channel(n.x)|(channel(n.y)<<7)|(channel(n.z)<<14)|
                    (unsigned(colour[i])<<21)|(unsigned(edge)<<29)|(1u<<30);
            }
        }
        if(qualify)for(int k=0;k<3;++k)for(unsigned i=0;i<height*height;++i) {
            s.overlap[k]+=source[k][i] && projected[k][i];
            s.either[k]+=source[k][i] || projected[k][i];
        }
    }
};
#include "forest_detail.inl"
}
#include "orchard.inl"
Library::Library(bool qualify,Crown crown) {
    words.resize(types);
    spatial::cellPlanes(6,[&](Vec n,double r){
        words.insert(words.end(),{real(n.x),real(n.y),real(n.z),real(r)});
    });
    valid(words.size()==barkBase);
    words.resize(sprayBase+1+types);
    Words tiles;
    for(int i=0;i<types;++i) {
        words[i]=unsigned(words.size());
        Tree t{Species(i),crown};
        auto &s=report[i];
        s.limbs=int(t.limbs.size());s.sprays=int(t.leaves.size());
        Field(t,qualify,i<reed).pack(words,s,qualify);
        words[sprayBase+1+i]=Word(s.halfWidth)|(Word(s.top)<<8);
        if(i<reed)carve(t,Species(i),words,tiles,!qualify);
    }
    words[barkBase]=unsigned(words.size());
    words.insert(words.end(),tiles.begin(),tiles.end());
    words[sprayBase]=unsigned(words.size());
    bakeSprays(words);
    valid(libraryOffset+words.size()<=maxWords);
}
const Library &library() {
    static const Library instance=[] {
        if(Library::loader)if(auto model=Library::loader())return std::move(*model);
        return Library{};
    }();
    return instance;
}

Stand::Stand(const formations::Landscape &map,const spatial::Geology &g) {
    using M=formations::Landscape;
    // Reject sites where roots would hang over a cliff. Invert the
    // shader's world-to-model rotation before sampling each root tip.
    static const auto roots=[]{
        std::array<std::array<Vec,11>,reed> tips;
        for(int i=0;i<reed;++i)tips[i]=Tree(Species(i)).tips;
        return tips;
    }();
    focus.fill(-1);
    regional=g.riverlands();
    using R=spatial::Riverlands;
    R plan{g.regionSeed()};
    std::array<std::vector<std::pair<double,int>>,types> candidates;
    unsigned seed=g.regionSeed()^0x6941;
    // A shared world-space field keeps prairie groves together across
    // providers. The eastern sheet samples more candidates per hectare
    // and screens them further against the local relief and climate.
    auto thicket=[&](double x,double z) {
        return noise(x,z,87,seed+28)+.53*noise(x,z,27,seed+29);
    };
    auto prairie=[&](double patch,double wet) {
        return std::lerp(.006+.64*ramp(.86,1.28,patch),.85,wet);
    };
    auto surface=[&](double x,double z){
        double u=(x-M::x0)/4,v=(z-M::z0)/4;
        int i=int(u),j=int(v);
        u-=i;v-=j;
        return map.height(i,j)*(1-std::max(u,v))+map.height(i+1,j+1)*std::min(u,v)+
               std::abs(u-v)*(u>v?map.height(i+1,j):map.height(i,j+1));
    };
    for(int z0=M::z0+6;z0<M::z0+M::edge-6;z0+=6)
    for(int x0=M::x0+6;x0<M::x0+M::edge-6;x0+=6) {
        Random rng{hash(x0,z0,seed)};
        double x=x0+4.7*(rng()-.5),z=z0+4.7*(rng()-.5);
        double u=(x-M::x0)/4,v=(z-M::z0)/4;
        int i=int(u),j=int(v);
        double a=map.height(i,j),b=map.height(i+1,j),c=map.height(i,j+1),d=map.height(i+1,j+1);
        double y=surface(x,z);
        double slope=std::max({a,b,c,d})-std::min({a,b,c,d});
        if(y>285 || slope>6.)continue;
        bool shore=M::wetStation(i,j) && y>=96 && y<98;
        if(M::wetStation(i,j) && y<96)continue;
        auto zone=map.station(i,j).province;
        auto region=regional?plan.at(x,z):R::Sample{};
        if(regional && region.bank()<6.)continue;
        if(zone==M::dunes || zone==M::playa || zone==M::wash)continue;
        Random herbs{hash(x0,z0,seed+4)};
        auto cover=map.rock(i,j);
        bool gravel=cover==spatial::Rock::gravel || cover==spatial::Rock::sand;
        bool stony=gravel || y>155 || slope>2.6 || x>1380 || zone==M::caldera;
        double under=noise(x,z,18,seed+9);
        auto patch=[&](Species k,double size,double dx,double dz){
            double px=x+dx,pz=z+dz;
            if(px<321 || px>1855 || pz<385 || pz>1919)return;
            double ground=surface(px,pz);
            if(std::abs(ground-y)>1.8 || (shore && ground<95.9))return;
            trees.push_back({{px,ground,pz},size,tau*herbs(),k,mix(herbs.state)});
        };
        if(shore || (zone==M::rift && slope>1.3) || herbs()<ramp(.09,.77,under)*(stony?.38:.64)){
            int count=1+int(herbs()*(shore?10:stony?4:5));
            for(int h=0;h<count;++h) {
                double dir=tau*herbs(),r=herbs()*2.;
                bool stone=shore?herbs()<.25:stony;
                double scale=stone?(shore?.004:.009)+sq(herbs())*(shore?.006:.042):.004+.010*herbs();
                patch(stone?scree:shore?reed:heather,scale,std::cos(dir)*r,std::sin(dir)*r);
            }
        }
        if(gravel || shore || y>205 || slope>3.9 || zone==M::caldera)continue;
        auto climate=g.habitat(x,z,y);
        double rain=climate.moisture+.16*noise(x,z,110,seed)+.15*ramp(1430,940,x);
        double warmth=climate.warmth+.08*noise(x,z,38,seed+1);
        double stand=noise(x,z,47,seed+2)+.46*noise(x,z,17,seed+3);
        bool wet=zone==M::marsh || zone==M::meadows;
        bool arid=zone==M::badlands || zone==M::rift || x>1440;
        double density=ramp(-.48,.56,stand)*ramp(205,142,y)*ramp(4,1.1,slope);
        bool grassland=regional && region.area==R::prairie;
        bool bank=grassland && region.bank()<38.;
        if(grassland) {
            double gallery=ramp(57.,5.,region.bank());
            double grove=prairie(thicket(x,z),gallery);
            // Leave local highland and tarn-margin copses amid the grass.
            density*=std::max(grove,.08*ramp(80.,122.,y));
            if(y<80. && cover!=spatial::Rock::clay)wet=false;
        }
        if(rng()>density*(arid?.16:wet?.64:.84))continue;
        double roll=rng();
        Species kind;
        if(bank && rain>.67 && warmth>.47 && roll<.35)kind=redwood;
        else if(bank)kind=roll<.67?willow:ash;
        else if(wet && y<100) kind=roll<.49?reed:roll<.85?willow:ash;
        else if(grassland && y<80)kind=arid?acacia:roll<.7?oak:ash;
        else if(y>145 || warmth<.41 || zone==M::icefield)kind=roll<.55?fir:pine;
        else if(arid || rain<.3)kind=warmth>.48?acacia:pine;
        else if(rain>.67 && warmth>.47 && x<1150 && roll<.68)kind=redwood;
        else if(y>117 || warmth<.55)kind=roll<.31?birch:roll<.6?fir:pine;
        else kind=roll<.37?oak:roll<.68?ash:roll<.86?birch:pine;
        constexpr double sizes[]={.089,.076,.15,.084,.081,.058,.069,.052,.014};
        double scale=sizes[kind]*(.35+.88*std::pow(rng(),.74));
        double angle=tau*rng();
        if(kind<reed) {
            double c=std::cos(angle)*scale,s=std::sin(angle)*scale;
            bool hanging=std::any_of(roots[kind].begin(),roots[kind].end(),[&](Vec tip){
                double tx=x+c*tip.x+s*tip.z,tz=z-s*tip.x+c*tip.z;
                return tx<M::x0 || tz<M::z0 || tx>=M::x0+M::edge || tz>=M::z0+M::edge ||
                       surface(tx,tz)<y+scale*tip.y;
            });
            if(hanging)continue;
        }
        double score=(1.-slope*.24)*scale*ramp(0,30,std::min({x-320,z-384,1856-x,1920-z}));
        candidates[kind].emplace_back(score,int(trees.size()));
        trees.push_back({{x,y,z},scale,angle,kind,mix(rng.state)});
        if(slope<2 && kind!=reed && herbs()>.71) {
            int count=1+int(4*herbs());
            for(int j=0;j<count;j++) {
                double a=tau*herbs(),r=scale*(13+27*herbs());
                patch(arid?scree:heather,.004+.007*herbs(),std::cos(a)*r,std::sin(a)*r);
            }
        }
    }

    // Prefer gaps on the sunlit side. Score a few candidates, avoiding
    // intervening crowns and local banks, before selecting each viewpoint.
    for(int k=0;k<types;++k) {
        auto &list=candidates[k];
        std::sort(list.rbegin(),list.rend());
        double best=-1e9;
        for(size_t l=0;l<std::min<size_t>(16,list.size());++l) {
            auto [score,index]=list[l];
            auto &tree=trees[index];
            for(int step=0;step<8;++step) {
                double angle=tau*(.045+.125*step);
                auto dir=radial(angle,1.,0);
                double reach=tree.scale*(k==willow?204:k==reed?193:232);
                auto eye=tree.p+dir*reach;
                if(eye.x<325 || eye.x>1850 || eye.z<390 || eye.z>1914)continue;
                auto level=[&](Vec p){return surface(p.x,p.z);};
                double rise=level(eye)-tree.p.y;
                double quality=score*42-std::abs(rise)-2.1*dir.x+.75*dir.z;
                for(double u:{8.,16.,32.,64.}) {
                    auto p=tree.p+Vec{-.8,.51,.317}*u;
                    if(p.x>=322 && p.z<1917 && level(p)>p.y+tree.scale*40.)quality-=2;
                }
                for(double u:{.25,.5,.75})
                    quality-=4*std::max(0.,level(tree.p+dir*(reach*u))-tree.p.y-u*rise-.6);
                if(quality<=best)continue;
                for(auto &other:trees) {
                    if(&tree==&other || other.species>=reed)continue;
                    auto delta=other.p-tree.p;
                    double t=std::clamp(dot(delta,dir),0.,reach);
                    if(t<=0.)continue;
                    double radius=other.scale*(other.species==redwood?34:61);
                    double space=sq(delta.x-t*dir.x)+sq(delta.z-t*dir.z);
                    if(space<sq(radius+1.))quality-=10.*(1.-space/sq(radius+1.));
                    if(quality<=best)break;
                }
                if(quality>best) {
                    best=quality;focus[k]=index;
                    viewpoint[k]=eye+Vec{0,rise+(k==reed?.8:1.95),0};
                }
            }
        }
    }
    if(!regional)return;
    // Populate the rest on the continuous metre relief. Marsh banks stay
    // open for emergent vegetation, unlike the wooded rivers and lake.
    constexpr double density[]={.01,.76,.24,.94,.73,.11,.34,.74,0.,.013,.043,0.,.37,0.};
    static_assert(std::size(density)==R::count);
    for(int a=-1990;a<1990;a+=10)for(int b=-1990;b<1990;b+=10) {
        Random rng{hash(a,b,seed+58)};
        double x=a+8*rng(),z=b+8*rng();
        if((x>=312 && x<1864 && z>=376 && z<1928) ||
           (std::abs(x)<242 && z> -105 && z<178) ||
           (std::abs(x+96)<118 && z>486 && z<795) ||
           (std::abs(x-291)<32 && std::abs(z-266)<33) ||
           (std::abs(x+880)<60 && std::abs(z-16)<60) ||
           (std::abs(x+252)<29 && std::abs(z-1269)<29))continue;
        auto p=plan.at(x,z);
        if(p.bank()<3)continue;
        double wet=ramp(57.,5.,p.bank());
        double patch=thicket(x,z);
        double rate=std::lerp(density[p.area],.85,wet)*ramp(-1.05,.09,patch);
        if(p.area==R::prairie)rate=prairie(patch,wet);
        if(p.area==R::marsh)rate=.31*ramp(.64,1.21,patch)*ramp(35.,98.,p.bank());
        if(rng()>=rate)continue;
        double y=g.relief(x,z);
        // Rebuild the seeded stand from original ground alone. A saved cut
        // must never shift the random sequence for unrelated trees.
        auto core=g.column(int(std::floor(x)),int(std::floor(z)));
        auto [lo,hi]=core.upperGap();
        if(y>210 || (p.bank()<28 && y<plan.stage(z)+.7) || std::abs(core.top-y)>2 ||
           (hi>lo && hi>=core.top))continue;
        double pick=rng();
        Species kind=pick<.42?oak:pick<.72?ash:birch;
        if(wet>.42 || p.area==R::marsh)kind=pick<.61?willow:pick<.86?ash:reed;
        else if(p.area==R::prairie)kind=pick<.69?oak:ash;
        else if(p.area==R::foothills || p.area==R::uplands || y>127)kind=pick<.54?fir:pine;
        else if(p.area==R::oldGrowth)kind=pick<.67?redwood:pick<.93?oak:fir;
        else if(p.area==R::badlands || p.area==R::steppe)kind=acacia;
        else if(p.area==R::wetWood)kind=pick<.47?redwood:pick<.73?ash:willow;
        double size=kind==reed?.015:kind==redwood?.162:kind==pine?.106:.091;
        double scale=size*(.52+.79*rng()),angle=tau*rng();
        double sink=0.;
        if(kind<reed) {
            double c=std::cos(angle)*scale,s=std::sin(angle)*scale;
            // Sink the buttress into shallow slopes, retaining a bounded
            // exposed trunk. Reject cliffs instead of suspending root tips.
            double base=y;
            for(auto tip:roots[kind]) {
                double ground=g.relief(x+c*tip.x+s*tip.z,z-s*tip.x+c*tip.z);
                base=std::min(base,ground-scale*tip.y);
            }
            if(y-base>scale*21.)continue;
            sink=y-base;
        }
        // Preserve the recipe's decisions and original buttress depth.
        // Only the final height uses the accepted support at this root.
        y=clearing::landSkin(g,x,z).height-sink;
        trees.push_back({{x,y,z},scale,angle,kind,mix(rng.state)});
    }
}

spatial::Geology::View Stand::inspect(Species kind,bool crown) const {
    auto &t=trees.at(focus.at(kind));
    Vec dir=viewpoint[kind]-t.p;
    dir.y=0;
    dir=dir*(1./length(dir));
    double c=std::cos(t.angle),s=std::sin(t.angle);
    Tree source(kind);
    auto world=[&](Vec local) {
        Vec p=local-Vec{80,12,80};
        return Vec{p.x*c+p.z*s,p.y,p.z*c-p.x*s};
    };
    Vec aim=t.p+world(source.limbs[kind==fir?22:23].b)*t.scale;
    if(kind==fir && !crown) {
        // Look between the lowest boughs.
        double best=-1.e9;
        for(int j=0;j<24;j++) {
            auto d=radial(tau*j/24,1.,0.);
            double nearest=1e3;
            for(auto &spray:source.leaves) {
                auto delta=world(spray.centre)-(aim-t.p)*(1./t.scale);
                auto q=delta-d*std::clamp(dot(delta,d),5.,13.);
                nearest=std::min(nearest,dot(q,q)-sq(spray.radius.x));
            }
            if(nearest>best){best=nearest;dir=d;}
        }
    }
    if(crown) {
        // Pick an exposed cluster along the bright edge of this model.
        double best=-1e9;
        for(auto &spray:source.leaves) {
            Vec q=world(spray.centre);
            double score=dot(q,dir)+spray.radius.x-.12*std::abs(q.y-96);
            if(score>best){aim=t.p+q*t.scale;best=score;}
        }
    }
    double reach=crown?24.:kind==redwood?31.:kind==fir?13.:20.;
    return {aim+(dir*reach+Vec{0,crown?4.:0.,0})*t.scale,aim,names[kind]};
}

// A tile indexes instances overlapping its column. The directory and all
// references use relative word offsets, independent of GPU allocation.
Words Stand::publish() const {
    int across=regional?250:tiles;
    int count=across*across;
    double x0=regional?-2000.:320.,z0=regional?-2000.:384.,pitch=regional?16.:12.;
    struct Tile {std::vector<unsigned> refs;double low=1e4,high=-1e4;};
    std::vector<Tile> cells(count);
    Words data(instanceWord(0));
    for(auto &t:trees) {
        unsigned p=unsigned(data.size());
        data.insert(data.end(),{real(t.p.x),real(t.p.y),real(t.p.z),real(t.scale),
            real(std::cos(t.angle)),real(std::sin(t.angle)),unsigned(t.species),t.variation});
        // Include every rotated cell corner, with a small margin for float
        // transforms. Understorey shading also needs the root footprint.
        auto &model=library().report[t.species];
        double radius=t.scale*(regional?std::max(22.,std::sqrt(model.radius2)+.1):114.);
        auto index=[&](double p){return std::clamp(int(p/pitch),0,across-1);};
        for(int j=index(t.p.z-z0-radius);j<=index(t.p.z-z0+radius);++j)
        for(int i=index(t.p.x-x0-radius);i<=index(t.p.x-x0+radius);++i) {
            auto &cell=cells[i+across*j];
            cell.refs.push_back(p);
            cell.low=std::min(cell.low,t.p.y-12*t.scale-4.);
            cell.high=std::max(cell.high,t.p.y+(regional?model.top-12:212)*t.scale+4.);
        }
    }
    valid(data.size()==instanceWord(unsigned(trees.size())));
    for(int i=0;i<count;++i) {
        auto &t=cells[i];
        data[1+i*4]=unsigned(data.size());data[2+i*4]=unsigned(t.refs.size());
        data[3+i*4]=real(t.low);data[4+i*4]=real(t.high);
        data.insert(data.end(),t.refs.begin(),t.refs.end());
    }
    data[0]=libraryOffset;
    valid(data.size()<=libraryOffset && libraryOffset+library().words.size()<=maxWords);
    return data;
}
} // namespace clearing::forest
