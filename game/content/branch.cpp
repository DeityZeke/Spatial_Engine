#include "branch.hpp"

namespace clearing::botany {
std::string Arrangement::save(const Kit &kit,const Garden &g)const{
    require(unsigned(study)<3 && pick<=5,"Invalid branch recipe");
    require(selected<g.plants.size() || (!selected && g.plants.empty() && !solo),"Bad selection");
    return "GARDEN3 1 "+std::to_string(unsigned(study))+" "+std::to_string(pick)+" "+
        std::to_string(selected)+" "+std::to_string(solo)+"\n"+kit.save(g,0);
}
std::shared_ptr<Kit> Arrangement::read(std::string text,Garden &g){
    auto end=text.find('\n');
    require(end<32 && text.size()<=660032 && text.starts_with("GARDEN3 1 ") &&
        text.substr(end+1,10)=="GARDEN2 0\n","Invalid branch recipe");
    std::istringstream header(text.substr(10,end-10));
    header.imbue(std::locale::classic());
    unsigned version,blade,index,single,zero;
    require(header>>version>>blade>>index>>single && version<3 && blade<=5 && single<=1 &&
        header.eof(),"Invalid branch settings");
    Garden draft;
    auto result=Kit::read(text.substr(end+1),draft,zero);
    require(index<draft.plants.size() || (!index && draft.plants.empty() && !single),"Invalid selection");
    g=std::move(draft);
    *this={Study(version),blade,index,bool(single)};
    return result;
}

namespace {
struct Builder:Specimen {
    unsigned seed;
    explicit Builder(unsigned s):seed(s){}
    double random(){seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.;}
    unsigned part(unsigned parent,double socket,Role role,Vec axis,double radius,double end,
                  unsigned colour,double roll=0.,double thickness=0.){
        Vec w=unit(axis),u=unit(cross(std::abs(w.y)<.98?Vec{0,1,0}:Vec{0,0,1},w));
        source.push_back({parent,role,socket,axis,u*std::cos(roll)+cross(w,u)*std::sin(roll),
                          radius,thickness?thickness:radius,end,colour});
        return unsigned(source.size());
    }
    void bladeAt(unsigned parent,unsigned profile,Vec delta,unsigned tint,double roll){
        constexpr double ratio[]{.249,.236,.036,.255,.076};
        constexpr double thickness[]{.0024,.002,.00085,.002,.0017};
        part(parent,parent?1.:0.,profile==2?needle:profile==3?petal:profile==4?blade:leaf,delta,
             length(delta)*ratio[profile],-1.-profile,tint,roll,thickness[profile]);
    }
    void cluster(unsigned parent,double socket,Vec axis,unsigned bank,double roll){
        // Bound the local packet conservatively about its central axis.
        part(parent,socket,twig,axis,.64*length(axis),-10.-bank,0,roll,.001);
    }
};
}
Specimen Fine::shoot(unsigned species,unsigned variant,unsigned profile){
    Builder s(741+variant*109+species*57);
    // Unit shoot. Two leaning lengths share a joint. Stalks enter the
    // underside of each native leaf at the middle of its first layer.
    bool fir=species==pine;
    unsigned bark=species==birch?0x94725a:0x724629;
    auto base=s.part(0,0,twig,{0,.033,.51},.017,.68,bark);
    auto tip=s.part(base,1,twig,{.025*(int(variant)-1),.052,.49},.0116,.26,bark);
    int n=fir?48:species==birch?13:15;
    for(int i=0;i<n;++i){
        double f=.12+.86*(i+.7*s.random())/n;
        auto p=f<.51?base:tip;
        double at=f<.51?f/.51:(f-.51)/.49;
        double a=i*2.39996+variant+.44*s.random();
        Vec axis=unit(Vec{std::cos(a),std::sin(a)*(fir?1.:.56)+.13,.31+.62*s.random()});
        auto stalk=s.part(p,at,twig,axis*(fir?.012:.061),fir?.003:.005,.63,0x65732f);
        double l=(fir?.34:species==birch?.305:.328)*(.76+.43*s.random());
        auto c=fir?(i%3?0x244d26:0x366327):species==birch?(i%3?0xb1490b:0xd57814):
               (i%3?0x385914:0x62801b);
        s.bladeAt(stalk,profile,unit(axis+Vec{0,.12*s.random()-.06,.08})*l,c,.98*s.random()-.49);
    }
    return s;
}

Specimen Fine::reference(unsigned seed){
    Builder b(seed);
    auto a=b.part(0,0,branch,{.28,.19,.025},.038,.78,0x593623);
    auto fork=b.part(a,1,branch,{.29,.08,-.043},.030,.61,0x633922);
    auto end=b.part(fork,1,branch,{.24,.114,.055},.0184,.50,0x683b25);
    auto side=b.part(a,1,branch,{.118,.249,.086},.021,.65,0x603823);
    auto upper=b.part(side,1,branch,{.122,.19,-.032},.014,.57,0x71442b);
    for(unsigned i=0;i<9;++i){
        auto parent=i<4?end:i<7?upper:i==7?fork:side;
        double t=i==0||i==4?1.:.45+.53*b.random(),a=2.4*i+.46*b.random();
        Vec axis=unit({.54+.55*std::cos(a),.25+.63*std::sin(a),.59*std::cos(a+.84)});
        auto shoot=b.part(parent,t,twig,axis*(.12+.11*b.random()),.008,.48,0x73482a);
        b.cluster(shoot,1,unit(axis+Vec{0,.27,.11})*(.23+.081*b.random()),i%3,.82*b.random()-.41);
    }
    return b;
}

static Specimen attach(const forest::CrownModel &model,unsigned species,unsigned seed){
    Builder b(seed);
    auto &src=model.source;
    // The first leader starts below the root fan. Keep that offset in the
    // source chain, so fractional sockets on pine limbs remain exact.
    b.part(0,0,leader,{0,-11./16,0},.01,-9,0);
    bool fir=species==pine,white=species==birch;
    unsigned leaderId=0;
    for(auto &p:src){
        if(p.role==forest::Bough::spray)break;
        auto role=p.role==forest::Bough::leader?leader:p.role==forest::Bough::root?root:
                  p.role==forest::Bough::twig?twig:branch;
        auto id=b.part(p.parent+1,p.parent?p.socket:1.,role,(p.end-p.start)*(1./16.),p.radius/16.,
            p.field?-9.:p.tip/p.radius,white?(role==twig?0x805d41:0xada189):fir?0x5a3924:0x563825);
        if(role==leader)leaderId=id;
    }
    if(!fir)b.part(leaderId,1.,branch,{.09,.35,-.04},src[leaderId-2].tip/16.,.12,white?0xbdb090:0x553825);
    for(auto &bud:src)if(bud.role==forest::Bough::spray){
        // Use the production bud's ellipsoid to set spread, not occupancy.
        Vec r=(bud.end-bud.start)*(1./16.);
        auto &limb=src.at(bud.parent-1);
        Vec forward=unit(limb.end-limb.start);
        double phase=b.random()*6.283;
        int count=fir?6:white?5:6;
        for(int j=0;j<count;++j){
            double a=phase+2.39996*j;
            Vec aim=radial(a,.91,1.8*b.random()-(fir?.61:white?1.15:.8))+forward*.49;
            Vec axis=unit({aim.x*r.x,aim.y*r.y,aim.z*r.z});
            double span=std::clamp((r.x+r.y+r.z)*.41,fir?.275:.29,fir?.49:.54);
            b.cluster(bud.parent+1,1.,axis*(span*(.78+.41*b.random())),
                      species*3+unsigned(3*b.random()),6.283*b.random());
        }
    }
    return b;
}

Fine::Fine(const Garden &g,const Orchard &orchard,Arrangement settings,bool bare,bool hide,const Fine &previous){
    g.validate();
    require(orchard.kit && settings.pick<=5,"Missing native parts");
    auto &out=packet.words;
    unsigned count=unsigned(g.plants.size());
    if(settings.study==Study::tree)for(auto &p:g.plants)if(p.kind==hazel)count+=2;
    unsigned table=1+8*count;
    out.resize(table+14);out[0]=count;
    auto append=[&](const auto &words){
        require(out.size()+words.size()<=capacity,"Fine garden full");
        auto start=unsigned(out.size());
        out.insert(out.end(),words.begin(),words.end());
        return start;
    };
    for(unsigned i=0;i<5;++i){
        auto &d=orchard.kit->native[i].display;
        out[table+i]=append(d);nativeBytes+=d.size()*4;
    }
    std::map<Key,unsigned> offsets;
    auto prepare=[&](Key key,auto generate,unsigned hidden=0){
        if(auto b=offsets.find(key);b!=offsets.end())return b->second;
        std::shared_ptr<const Block> block;
        if(auto old=previous.blocks.find(key);old!=previous.blocks.end()){
            block=old->second;++reused;
        }else{
            auto s=generate();
            auto packed=Prepared::pack(s,bare,hidden,true);
            block=std::make_shared<Block>(Block{std::move(s),std::move(packed)});
        }
        blocks[key]=block;
        hierarchyBytes+=block->shape.source.size()*sizeof(Part);
        auto &w=block->packed;
        packet.nodes+=w[0];packet.components+=w[1];++packet.definitions;
        return offsets[key]=append(w);
    };
    unsigned entry=0,record=166;
    for(unsigned i=0;i<g.plants.size();++i){
        auto p=g.plants[i];
        unsigned species=p.kind<=birch?p.kind:oak;
        unsigned profile=settings.pick?settings.pick-1:species==pine?2:species==birch?1:0;
        if(settings.study==Study::branch || (settings.study==Study::tree && woody(p.kind))){
            for(unsigned v=0;v<3;++v){
                if(out[table+5+species*3+v])continue;
                auto start=prepare({3,v,species,profile,bare,false},[&]{return shoot(species,v,profile);});
                out[table+5+species*3+v]=start;
                sprayBytes+=(out.size()-start)*4;
            }
        }
        auto start=prepare({unsigned(settings.study),p.seed,p.kind,profile,bare,hide && settings.study==Study::branch},[&]()->Specimen{
            if(settings.study==Study::component){
                Builder single(0);
                single.bladeAt(0,profile,{.128,0,0},0xffffff,0);
                return single;
            }
            if(settings.study==Study::branch){
                auto b=reference(p.seed);
                for(auto &part:b.source)if(part.taper<=-10.)part.taper-=species*3;
                return b;
            }
            if(woody(p.kind))return attach(*orchard.trees.at(orchard.keys.at(i)),species,p.seed);
            auto result=Specimen::grow(p.kind,p.seed,true);
            for(auto &part:result.source){
                if(part.role==petal || part.role==blade || part.role==leaf){
                    unsigned which=part.role==petal?3:part.role==blade?4:1;
                    part.taper=-1.-which;
                    part.depth=part.role==petal?.0022:.0019;
                }
            }
            return result;
        },hide && settings.study==Study::branch?4:0);
        if(settings.study==Study::tree && woody(p.kind)){
            for(unsigned r=0;r<(p.kind==hazel?3:1);++r,record+=10){
                auto id=1+8*entry++;
                std::copy_n(orchard.words.begin()+record,5,out.begin()+id);
                out[id+3]=Prepared::real(std::bit_cast<float>(out[id+3])*16.);
                out[id+5]=Prepared::real(-std::bit_cast<float>(orchard.words[record+5]));
                out[id+6]=start;out[id+7]=p.id;
            }
            continue;
        }
        unsigned id=1+8*entry++;
        Vec origin=p.position();
        if(settings.study!=Study::tree)origin.y+=1.5;
        double a=p.yaw*.017453292519943295;
        auto put=[&](unsigned k,double x){out[id+k]=Prepared::real(x);};
        for(int k=0;k<3;k++)put(k,origin[k]);
        put(3,p.size*.01);put(4,std::cos(a));put(5,std::sin(a));
        out[id+6]=start;out[id+7]=p.id;
    }
}
}
