#pragma once
#include "spatial.hpp"
#include <bit>
#include <map>
#include <cmath>
#include <string>
#include <sstream>

// Authoring source in metres. A parent socket is a fraction along the
// parent axis. Child frame directions are in the specimen's own basis.
namespace clearing::botany {
using spatial::Vec;
using spatial::Box;
using spatial::dot;
using spatial::cross;
using spatial::length;
enum Kind:unsigned {oak,pine,birch,daisy,poppy,grass,reed,weed,hazel,kinds};
inline constexpr const char *names[]{"Oak","Pine","Birch","Daisy","Poppy","Grass","Reed","Weed","Hazel"};
enum Role:unsigned {leader,root,branch,twig,stem,leaf,needle,petal,disc,blade,catkin,roles};
inline constexpr const char *parts[]{"Leader","Root","Bough","Twig","Stem","Leaf","Needle","Petal","Centre","Blade","Seed head"};
inline constexpr unsigned maxPlants=20,capacity=720000;
inline void require(bool ok,const char *reason){if(!ok)throw std::invalid_argument(reason);}
struct Recipe {
    unsigned id{},kind{},seed{},size=100,yaw{};
    int x{},y{},z{}; // cm from workshop origin
    bool operator==(const Recipe &)const=default;
    Vec position()const{return Vec{double(x),double(y),double(z)}*.01;}
    void validate()const{
        require(id && id<=999999 && kind<kinds && seed>0 && seed<65536 && size>=35 && size<=160 && yaw<360,
                "Invalid plant, seed, angle or size");
        require(x>=450 && x<=1700 && z>=-1500 && z<=900 && y>=-300 && y<=100,"Outside the garden");
    }
};
struct Garden {
    std::vector<Recipe> plants;
    void validate()const {
        require(plants.size()<=maxPlants,"Garden is full");
        for(size_t i=0;i<plants.size();++i){
            auto &a=plants[i];a.validate();
            for(size_t j=0;j<i;++j) {
                auto &b=plants[j];
                require(a.id!=b.id,"Duplicate plant ID");
                require(a.x!=b.x || a.z!=b.z,"Root already placed here");
            }
        }
    }
    std::string encode()const{
        validate();
        std::ostringstream o;o.imbue(std::locale::classic());
        o<<"GARDEN1 "<<plants.size()<<'\n';
        for(auto &p:plants)o<<p.id<<' '<<p.kind<<' '<<p.seed<<' '<<p.size<<' '<<p.yaw<<' '<<p.x<<' '<<p.y<<' '<<p.z<<'\n';
        return o.str();
    }
    static Garden read(std::string bytes) {
        require(bytes.size()<=4096,"Oversize garden");
        std::istringstream s(bytes);s.imbue(std::locale::classic());
        std::string version;unsigned n;
        require(s>>version>>n && version=="GARDEN1" && n<=maxPlants,"Bad garden version or count");
        Garden g;
        while(n--){
            Recipe p;
            require(bool(s>>p.id>>p.kind>>p.seed>>p.size>>p.yaw>>p.x>>p.y>>p.z),"Incomplete plant");
            g.plants.push_back(p);
        }
        s>>std::ws;require(s.eof(),"Trailing garden data");
        g.validate();return g;
    }
};
inline Vec unit(Vec v){return v*(1./length(v));}
inline Vec radial(double a,double r,double h){return {r*std::cos(a),h,r*std::sin(a)};}
struct Part {
    unsigned parent; // 1-based, zero only for the basal leader
    Role role;
    double socket;
    Vec axis,right;
    double width,depth,taper;
    unsigned rgb;
    bool operator==(const Part &)const=default;
};
struct Specimen {
    std::vector<Part> source;
    static Specimen grow(unsigned kind,unsigned seed,bool detailed=false) {
        require(kind<kinds && seed && seed<=65535,"Invalid recipe");
        Specimen s;
        auto rnd=[state=seed]()mutable{
            state=1664525u*state+1013904223u;
            return double(state>>8)/16777216.;
        };
        // Tapered octagonal sections and pointed folded blades share the
        // same endpoint convention. Roll controls the midrib direction.
        auto add=[&](unsigned parent,Role role,double at,Vec v,double w,double d,double end,unsigned colour,double roll=0.) {
            Vec axis=unit(v);
            auto u=unit(cross(axis,std::abs(axis.y)<.96?Vec{0,1,0}:Vec{1,0,0}));
            auto right=u*std::cos(roll)+cross(axis,u)*std::sin(roll);
            s.source.push_back({parent,role,at,v,right,w,d,end,colour});
            return unsigned(s.source.size());
        };
        bool conifer=kind==pine,white=kind==birch,bush=kind==hazel;
        unsigned bark=white?0xeee2bb:conifer?0x73442f:0x724125;
        auto rod=[&](unsigned p,Role role,double at,Vec v,double r,double tip){
            return add(p,role,at,v,r,r,tip,bark);
        };
        constexpr double turn=2.39996323;
        if(kind<=birch || bush){
            double height=(conifer?9.8:white?7.9:bush?1.25:6.6)*(.92+.16*rnd());
            double radius=height*(white?.019:bush?.033:conifer?.026:.051);
            int levels=conifer?16:10;
            unsigned parent=0;
            double phase=rnd()*6.28;
            for(int i=0;i<levels;++i){
                double f=double(i+1)/levels;
                double r=radius*(1.05-.92*f);
                auto delta=radial(phase+f*5.+rnd()*.6,height/levels*(conifer?.035:white?.105:.17),height/levels);
                parent=rod(parent,leader,parent?1.:0.,delta,r+radius*.92/levels,r/(r+radius*.92/levels));
                if(!i)for(int j=0;j<7;++j)
                    rod(parent,root,.12,radial(turn*j+phase,radius*(1.6+rnd()),-height*.025),radius*.51,.18);
                if(f<(bush?.1:conifer?.23:.31))continue;
                // Drooping conifer tiers narrow toward the leader. Broad
                // crowns fork outward, while birch forks climb and hang.
                int ring=conifer?5:bush?3:1;
                for(int j=0;j<ring;++j){
                    double a=(i*ring+j)*turn+phase+rnd()*.5;
                    double spread=height*(conifer?.37*(1.08-f):white?.21:bush?.44:.50)
                        *(.78+.44*rnd())*(conifer?1.:1.-.5*f*f*f);
                    Vec v=radial(a,spread*.54,spread*(conifer?-.21:white?.62:.24));
                    auto limb=rod(parent,branch,.38+.6*rnd(),v,r*(conifer?.22:.45),.52);
                    int forks=conifer?3:bush?4:3;
                    for(int k=0;k<forks;++k){
                        double b=a+(k-(forks-1)*.5)*(conifer?.54:.86)+.25*rnd();
                        auto fork=rod(limb,branch,.63+.36*rnd(),
                            radial(b,spread*(.41+.28*rnd()),spread*(conifer?.06:.21+.33*rnd())),r*(conifer?.125:.24),.29);
                        int sprays=conifer?4:bush?7:11;
                        for(int m=0;m<sprays;++m){
                            double angle=b+turn*m+rnd()*.4;
                            double l=(bush?.14:conifer?.40:white?.45:.47)*(.6+.65*rnd());
                            auto t=rod(fork,twig,.60+.40*double(m+1)/sprays,
                                radial(angle,l,white?-l*.64:l*(.25+rnd())),l*.044,.24);
                            int blades=conifer?9:bush?7:15;
                            for(int h=0;h<blades;++h){
                                double theta=angle+turn*h;
                                double size=l*(conifer?.73+.35*rnd():.44+.35*rnd());
                                unsigned c=conifer?(h%3?0x246245:0x428157):white?(h%3?0xe6a533:0xffd653):
                                           (h%3?0x659629:0x97bb39);
                                add(t,conifer?needle:leaf,.12+.88*(h+1)/blades,
                                    radial(theta,size,size*(rnd()-.24)),size*(conifer?.18:.39),
                                    size*(conifer?.13:.12),0,c,rnd()*1.15-.58);
                            }
                        }
                    }
                }
            }
        }else{
            bark=0x4c732b;
            auto base=rod(0,stem,0,{0,.036,0},.012,.6);
            if(kind==grass || kind==reed) {
                for(int i=0;i<(kind==grass?28:12);++i){
                    double a=turn*i;
                    double h=(kind==grass?.39:.88)*(.47+.62*rnd());
                    auto p=rod(base,stem,.3+.7*rnd(),radial(a,h*.15,h*.57),.004,.65);
                    add(p,blade,1,radial(a,h*.41,h*.43),.012,.002,0,i%3?0x88a333:0xc9b649);
                    add(p,blade,.45,radial(a+.5,h*.39,h*.24),.014,.002,0,0x688331);
                    if(kind==reed && i%2)add(p,catkin,1,radial(a,.025,.13),.013,.013,0,0xa67331);
                }
            }else{
                bool red=kind==poppy;
                int count=kind==weed?5:red?3:2;
                for(int i=0;i<count;++i){
                    double a=turn*i+rnd()*.52,h=.29+.26*rnd();
                    auto p=rod(base,stem,1,radial(a,.055,h*.56),.005,.8);
                    auto q=rod(p,stem,1,radial(a+.55,.08,h*.44),.004,.62);
                    for(int j=0;j<6;++j){
                        double b=a+turn*j;
                        auto stalk=rod(j<4?p:q,stem,.18+.22*(j%4),radial(b,.035,.028),.0024,.62);
                        add(stalk,leaf,1,radial(b,.079,.052),.021,.003,0,j%2?0x568124:0x82ab32,.28);
                    }
                    auto up=unit(radial(a,.39,1));
                    auto u=radial(a+1.5707963,1,0),v=cross(up,u);
                    int n=red?7:kind==weed?5:detailed?17:13;
                    double w=kind==weed?.025:red?.068:.055;
                    for(int j=0;j<n;++j){
                        double t=6.2831853*j/n;
                        add(q,petal,1,(u*std::cos(t)+v*std::sin(t)+up*(.08+.26*rnd()))*w,
                            w*(red?.52:.22),w*(detailed?.14:.066),0,red?(j%2?0xf24a37:0xd62735):kind==weed?0xb189d7:0xfff4d2);
                        if(detailed)s.source.back().right=unit(cross(up,s.source.back().axis));
                    }
                    if(detailed)for(int i=0;i<12;++i){
                        double t=i*turn;
                        auto v0=(u*std::cos(t)+v*std::sin(t))*(.012*std::sqrt((i+1)/12.));
                        add(q,disc,1,up*(.022-.00045*i)+v0,.0035,.0035,.66,red?0x532238:i%2?0xfabb19:0xe8820b);
                    }
                    add(q,disc,1,up*.021,.018,.018,0,red?0x52202c:0xf6ac15);
                }
            }
        }
        return s;
    }
};

struct Prepared {
    using Words=std::vector<unsigned>;
    Words words;
    size_t components{},definitions{},nodes{};
    static unsigned real(double x){return std::bit_cast<unsigned>(float(x));}
    static void put(Words &v,Vec p){v.insert(v.end(),{real(p.x),real(p.y),real(p.z)});}
    // Store native pre-order subtree escape and the range of axes in each
    // leaf. One directory entry per placement references the shared tree.
    static Words pack(const Specimen &tree,bool bare=false,unsigned hidden=0,bool collars=false,
                      const std::array<Box,9> *sprays=nullptr) {
        std::vector<Vec> starts;
        std::vector<bool> omitted;
        std::vector<Box> boxes;
        std::vector<unsigned> refs;
        for(auto &p:tree.source){
            require(p.parent<=starts.size() && p.socket>=0 && p.socket<=1 &&
                p.role<roles && p.width>0 && p.depth>0 && length(p.axis)>.0001 &&
                std::abs(dot(unit(p.axis),p.right))<1.e-7 && std::abs(length(p.right)-1.)<1.e-7,
                "Invalid botanical frame");
            Vec a=p.parent?starts[p.parent-1]+tree.source[p.parent-1].axis*p.socket:Vec{};
            starts.push_back(a);
            omitted.push_back(starts.size()==hidden || (p.parent && omitted[p.parent-1]));
            if(omitted.back() || (bare && p.role>=leaf) || p.taper==-9)continue;
            refs.push_back(unsigned(starts.size()-1));
            auto b=a+p.axis;
            // Negative tags carry a native blade, invisible field axis (-9)
            // or a shared spray (-10 and below). Cover the raised ridge too.
            double r=std::hypot(p.width,p.depth*(p.taper<0?1.5:1.))+.00001;
            if(sprays && p.taper<=-10){
                auto box=sprays->at(unsigned(-10-p.taper));
                Vec centre=(box.hi+box.lo)*.5,half=(box.hi-box.lo)*.5;
                auto w=unit(p.axis),v=cross(w,p.right);
                double scale=length(p.axis);
                auto c=a+(p.right*centre.x+v*centre.y+w*centre.z)*scale;
                auto radius=[&](int k){return scale*(std::abs(p.right[k])*half.x+
                    std::abs(v[k])*half.y+std::abs(w[k])*half.z)+.00001;};
                Vec e{radius(0),radius(1),radius(2)};
                boxes.push_back({c-e,c+e});
                continue;
            }
            boxes.push_back({{std::min(a.x,b.x)-r,std::min(a.y,b.y)-r,std::min(a.z,b.z)-r},
                             {std::max(a.x,b.x)+r,std::max(a.y,b.y)+r,std::max(a.z,b.z)+r}});
        }
        spatial::bounds_detail::BoundsIndex index(boxes);
        unsigned n=unsigned(index.nodes.size());
        Words out{n,unsigned(boxes.size())};
        for(auto &node:index.nodes){
            put(out,node.bounds.lo);out.push_back(unsigned(node.end));
            put(out,node.bounds.hi);out.push_back(unsigned(node.begin*8+node.count));
        }
        for(auto k:index.slots){
            auto id=refs[k];auto &p=tree.source[id];
            // Overlap inclined end caps locally without moving sockets.
            auto w=unit(p.axis);
            double pad=collars && p.parent && p.taper>0 && p.role<=twig?
                std::min(.45*p.width,.08*length(p.axis)):0.;
            put(out,starts[id]-w*pad);out.push_back(p.rgb|(unsigned(p.role)<<24));
            put(out,w);out.push_back(real(length(p.axis)+pad*(1.+p.taper)));
            put(out,p.right);out.push_back(real(p.width));
            out.insert(out.end(),{real(p.depth),real(p.taper),id+1,p.parent});
        }
        return out;
    }
    explicit Prepared(const Garden &garden,bool bare=false,bool detailed=false) {
        garden.validate();
        std::map<std::pair<unsigned,unsigned>,unsigned> offsets;
        auto count=unsigned(garden.plants.size());
        Words data;
        words.push_back(count);
        for(auto &p:garden.plants){
            auto [it,fresh]=offsets.try_emplace({p.kind,p.seed},1+count*8+unsigned(data.size()));
            if(fresh){
                auto block=detailed && (p.kind<=birch || p.kind==hazel)?Words{0,0}:
                    pack(Specimen::grow(p.kind,p.seed,detailed),bare);
                require(1+count*8+data.size()+block.size()<=capacity,"Garden exceeds preview budget");
                nodes+=block[0];components+=block[1];++definitions;
                data.insert(data.end(),block.begin(),block.end());
            }
            put(words,p.position());words.push_back(real(p.size*.01));
            double a=p.yaw*.017453292519943295;
            words.insert(words.end(),{real(std::cos(a)),real(std::sin(a)),it->second,p.id});
        }
        words.insert(words.end(),data.begin(),data.end());
    }
};
} // namespace clearing::botany
