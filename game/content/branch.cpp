#include "branch.hpp"
#include "facet.hpp"

namespace clearing::botany {
std::string Arrangement::save(const Kit &kit,const Garden &g)const{
    require(unsigned(study)<3 && pick<=5,"Invalid branch recipe");
    require(selected<g.plants.size() || (!selected && g.plants.empty() && !solo),"Bad selection");
    style.validate();
    std::string header=style.mature?"GARDEN3 2 ":"GARDEN3 1 ";
    if(style.mature){
        header+=std::to_string(style.prepared)+" ";
        for(auto v:style.value)header+=std::to_string(v)+" ";
    }
    return header+std::to_string(unsigned(study))+" "+std::to_string(pick)+" "+
        std::to_string(selected)+" "+std::to_string(solo)+"\n"+kit.save(g,0);
}
std::shared_ptr<Kit> Arrangement::read(std::string text,Garden &g){
    auto end=text.find('\n');
    bool revised=text.starts_with("GARDEN3 2 ");
    require(end>=10 && end<80 && text.size()<=660080 && (revised || text.starts_with("GARDEN3 1 ")) &&
        text.substr(end+1,10)=="GARDEN2 0\n","Invalid branch recipe");
    std::istringstream header(text.substr(10,end-10));
    header.imbue(std::locale::classic());
    CrownStyle tuning;
    if(revised){
        tuning.mature=true;
        require(bool(header>>tuning.prepared),"Bad presentation mode");
        for(auto &v:tuning.value)require(bool(header>>v),"Missing crown parameter");
        tuning.validate();
    }
    unsigned version,blade,index,single,zero;
    require(header>>version>>blade>>index>>single && version<3 && blade<=5 && single<=1 &&
        header.eof(),"Invalid branch settings");
    Garden draft;
    auto result=Kit::read(text.substr(end+1),draft,zero);
    require(index<draft.plants.size() || (!index && draft.plants.empty() && !single),"Invalid selection");
    g=std::move(draft);
    *this={Study(version),blade,index,bool(single),tuning};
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

// Preserve endpoint sockets while reshaping a tapered axis into compatible
// shorter lengths. Child fractions select the corresponding new length.
static Specimen shapeWood(const Specimen &input,unsigned &hidden,double bend){
    struct Range {unsigned first,count;};
    std::vector<Range> ranges;
    Specimen shaped;
    for(auto p:input.source){
        if(p.parent){
            auto r=ranges.at(p.parent-1);
            double s=p.socket*r.count;
            auto k=std::min(unsigned(s),r.count-1);
            p.parent=r.first+k;
            p.socket=s-k;
        }
        unsigned id=unsigned(ranges.size()+1);
        unsigned n=bend>0 && p.taper>0 && p.role<=twig && length(p.axis)>.09?
            (p.role==branch?5u:2u):1u;
        ranges.push_back({unsigned(shaped.source.size()+1),n});
        if(n==1){shaped.source.push_back(p);continue;}
        Vec w=unit(p.axis),u=p.right,v=cross(w,u);
        double phi=id*2.399963;
        double amount=std::min(length(p.axis)*.085,p.width*1.4)*bend;
        auto point=[&](double t){
            double bell=4*t*(1.-t);
            return p.axis*t+(u*(std::sin(phi)+.63*(2*t-1))+v*(std::cos(phi)-.51*(2*t-1)))*(amount*bell);
        };
        auto radius=[&](double t){return p.width*std::lerp(1.,p.taper,t+.045*bend*std::sin(6.28*t+phi)*4*t*(1.-t));};
        for(unsigned j=0;j<n;++j){
            double a=double(j)/n,b=double(j+1)/n;
            Part segment=p;
            if(j){segment.parent=unsigned(shaped.source.size());segment.socket=1.;}
            segment.axis=point(b)-point(a);
            auto axis=unit(segment.axis);
            segment.right=unit(u-axis*dot(u,axis));
            segment.width=radius(a);segment.depth=segment.width*(1.-.07*std::min(bend,1.));
            segment.taper=radius(b)/segment.width;
            shaped.source.push_back(segment);
        }
    }
    if(hidden)hidden=ranges.at(hidden-1).first;
    return shaped;
}

static Specimen spray(unsigned species,unsigned variant,unsigned profile,const CrownStyle &style){
    using D=CrownStyle;
    auto &d=style.value;
    Builder b(741+variant*109+species*57);
    bool fir=species==pine,white=species==birch;
    unsigned bark=white?0x907457:0x593923;
    double bend=d[D::bend]*.01;
    // Generate the scaffold first. Thinning never moves the surviving blades,
    // lateral twigs or sockets and cannot perturb the next bud.
    auto main=b.part(0,0,twig,{0,.043*bend,.52},.018,.69,bark);
    b.part(main,1,twig,{.064*(int(variant)-1)*bend,.095*bend,.48},.01242,.29,bark);
    for(unsigned j=0;j<d[D::forks];++j){
        double a=2.39996*j+variant*.86;
        Vec axis=unit(Vec{.8*std::cos(a),.67*std::sin(a),.79})*(.69-.067*j);
        b.part(j<2?1:2,j<2?.41+.4*j:.22,twig,axis,.010,.29,bark);
    }
    for(unsigned j=0;j<2+d[D::forks];++j){
        auto axis=unit(b.source[j].axis),u=b.source[j].right,v=cross(axis,u);
        unsigned n=(fir?28:white?9:10)+(j<2?0:unsigned(fir?12:4));
        unsigned candidates=(14*n+9)/10;
        for(unsigned i=0;i<candidates;++i){
            double at=.09+.90*(i+.72*b.random())/candidates;
            double a=2.39996*i+variant+.45*b.random()+j*1.68;
            Vec ray=unit(u*std::cos(a)+v*std::sin(a)*(fir?1.:.56)+axis*(.29+.57*b.random()));
            double l=(fir?.335:white?.302:.328)*(.74+.47*b.random())*(j<2?1.:.88);
            double roll=(2.*b.random()-1.)*d[D::inclination]*.01745329252;
            if((i*41+variant*17+j*31)%100>=d[D::density]*100/140)continue;
            auto stalk=b.part(j+1,at,twig,ray*(fir?.014:.052),fir?.0027:.0045,.61,0x65732f);
            unsigned ink=fir?(i%3?0x396324:0x58832b):white?(i%3?0xb4500f:0xd67b16):(i%3?0x405e19:0x6a8722);
            b.bladeAt(stalk,profile,unit(ray+axis*.11)*(l*d[D::size]*.01),ink,roll);
        }
    }
    return b;
}

static Specimen attach(const forest::CrownModel &model,unsigned species,unsigned seed,const CrownStyle &style){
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
        auto &dial=style.value;
        bool skipped=style.mature && (bud.parent*15731u+seed*7919u)%101<dial[CrownStyle::gaps];
        int count=style.mature?(fir?3:2):fir?6:white?5:6;
        for(int j=0;j<count;++j){
            double a=phase+2.39996*j;
            Vec aim=radial(a,.91,1.8*b.random()-(fir?.61:white?1.15:.8))+forward*.49;
            Vec axis=unit({aim.x*r.x,aim.y*r.y,aim.z*r.z});
            double span=std::clamp((r.x+r.y+r.z)*.41,fir?.275:.29,fir?.49:.54);
            double socket=1.;
            if(style.mature){
                // One assembly grows from the tip. The others meet the
                // parent at different fractions, including the inner crown.
                if(j)socket=.47+.46*b.random();
                span*=dial[CrownStyle::spread]*.01*(fir?1.12:1.16);
            }
            b.cluster(bud.parent+1,socket,axis*(span*(.78+.41*b.random())),
                      species*3+unsigned(3*b.random()),6.283*b.random());
            if(skipped)b.source.pop_back(); // same draws for every remaining bud
        }
    }
    return b;
}

// A shoot has a single native blade profile. Sample clipped cells in its
// source frame once, then scatter the same samples through each stalk frame.
static Prepared::Words bakeSpray(const Prepared::Words &w,const Kit &kit,unsigned profile){
    struct Sample {Vec p;unsigned paint;};
    std::vector<Sample> samples;
    auto asset=authored::decode(kit.filesData.at(profile));
    auto &blade=kit.native[profile];
    auto image=asset.inspection();
    asset.each([&](mvx::Key k,unsigned cell){
        for(double x:{-.25,.25})for(double z:{-.25,.25}){
            auto i=inspection::planes(image.words,cell);
            auto read=[&]{return std::bit_cast<float>(image.words.at(i++));};
            bool inside=true;
            for(auto n=image.words.at(i++);n;--n){
                double a=read();(void)read();
                double c=read(),limit=read();
                if(a*x+c*z>limit)inside=false;
            }
            if(inside)samples.push_back({{(k[0]+.5+x)/blade.length,double(k[1]),(k[2]+.5+z)*2/blade.width-1},
                               asset.palette.at(cell&4095)});
        }
    });
    auto get=[&](unsigned i){return double(std::bit_cast<float>(w.at(i)));};
    auto at=[&](unsigned i)->Vec{return {get(i),get(i+1),get(i+2)};};
    Vec lo=at(2),span=at(6)-lo;
    // One byte per facet records which of its eight children contain
    // samples. This preserves more of the silhouettes of narrow needles.
    Prepared::Words out(18+16384+8192);
    out[0]=0xffffffffu;
    std::copy_n(w.begin()+2,8,out.begin()+2);
    std::vector<float> best(32768,1.f);
    unsigned colours=0;
    auto pigment=[&](unsigned rgb){
        unsigned closest=0,score=~0u;
        for(unsigned j=0;j<colours;++j){
            auto c=out[10+j];
            if(c==rgb)return j;
            unsigned d=0;
            for(int shift:{0,8,16}){
                int delta=int(rgb>>shift&255)-int(c>>shift&255);
                d+=delta*delta;
            }
            if(d<score){closest=j;score=d;}
        }
        if(colours==8)return closest;
        out[10+colours]=rgb;
        return colours++;
    };
    auto stamp=[&](Vec p,Vec n,unsigned ink,bool wood){
        auto q=(p-lo)*32.;
        q={q.x/span.x,q.y/span.y,q.z/span.z};
        if(q.x<0 || q.y<0 || q.z<0 || q.x>=32 || q.y>=32 || q.z>=32)return;
        unsigned x=unsigned(q.x),y=unsigned(q.y),z=unsigned(q.z);
        unsigned i=x+32*(z+32*y);
        Vec delta=q-Vec{x+.5,y+.5,z+.5};
        unsigned child=(delta.x>=0)+2*(delta.y>=0)+4*(delta.z>=0);
        out[18+16384+(i>>2)]|=1u<<(8*(i&3)+child);
        double dist=dot(delta,delta);
        if(dist>=best[i])return;
        auto f=facet(n,wood?1.:dot(delta,n),ink/7.);
        if(!f)return;
        best[i]=float(dist);
        auto &word=out[18+(i>>1)];
        unsigned shift=16*(i&1);
        word=(word&~(65535u<<shift))|(f<<shift);
    };
    for(unsigned b=2+w[0]*8;b<w.size();b+=16){
        Vec p=at(b),axis=at(b+4),u=at(b+8),v=cross(axis,u);
        auto tint=w[b+3]&0xffffffu;
        Vec n=unit({v.x*span.x,v.y*span.y,v.z*span.z});
        if(get(b+13)>0){
            auto ink=pigment(tint);
            int steps=int(std::ceil(get(b+7)*96/std::min({span.x,span.y,span.z})));
            for(int i=0;i<=steps;++i)stamp(p+axis*(get(b+7)*i/steps),n,ink,get(b+11)>.008);
            continue;
        }
        unsigned base=profile==3?0xf0dfbc:0x77a540;
        for(auto &[a,colour]:samples){
            unsigned ink=0;
            for(int shift:{0,8,16})
                ink|=std::min(255u,(tint>>shift&255)*(colour>>shift&255)/(base>>shift&255))<<shift;
            stamp(p+axis*(get(b+7)*a.x)+v*(get(b+12)*a.y)+u*(get(b+11)*a.z),n,pigment(ink),false);
        }
    }
    return out;
}

Fine::Fine(const Garden &g,const Orchard &orchard,Arrangement settings,bool bare,bool hide,const Fine &previous){
    g.validate();
    require(orchard.kit && settings.pick<=5,"Missing native parts");
    style=settings.style;style.validate();
    kit=orchard.kit;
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
    std::array<Box,9> bounds{};
    std::map<Key,unsigned> offsets;
    auto prepare=[&](Key key,auto generate,unsigned hidden=0){
        if(auto b=offsets.find(key);b!=offsets.end())return b->second;
        std::shared_ptr<const Block> block;
        // The view toggle swaps packets from the same cached source. A
        // shelf reload invalidates raster data even with the same file IDs.
        auto current=style,prior=previous.style;
        current.prepared=prior.prepared;
        bool bank=std::get<0>(key)==3;
        if(auto old=previous.blocks.find(key);old!=previous.blocks.end() &&
           current==prior && (!bank || kit==previous.kit)){
            block=old->second;++reused;
        }else{
            auto s=generate();
            if(style.mature && !bank && (settings.study==Study::branch ||
                (settings.study==Study::tree && woody(std::get<2>(key)))))
                s=shapeWood(s,hidden,style.value[CrownStyle::bend]*.01);
            auto packed=Prepared::pack(s,bare,hidden,true,style.mature && !bank?&bounds:nullptr);
            Prepared::Words image;
            if(style.mature && bank && !bare)image=bakeSpray(packed,*kit,std::get<3>(key));
            block=std::make_shared<Block>(Block{std::move(s),std::move(packed),std::move(image)});
        }
        blocks[key]=block;
        hierarchyBytes+=block->shape.source.size()*sizeof(Part);
        auto &w=block->packed;
        packet.nodes+=w[0];packet.components+=w[1];++packet.definitions;
        if(style.prepared && !block->surface.empty()){
            surfaceBytes+=4*block->surface.size();
            return offsets[key]=append(block->surface);
        }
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
                auto start=prepare({3,v,species,profile,bare,false},[&]{return style.mature?spray(species,v,profile,style):shoot(species,v,profile);});
                out[table+5+species*3+v]=start;
                auto corner=[&](unsigned k)->Vec{
                    auto f=[&](unsigned i){return std::bit_cast<float>(out.at(start+i));};
                    return {f(k),f(k+1),f(k+2)};
                };
                bounds[species*3+v]={corner(2),corner(6)};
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
                for(auto &part:b.source)if(part.taper<=-10.){
                    part.taper-=species*3;
                    if(style.mature){
                        part.axis=part.axis*(style.value[CrownStyle::spread]*.01);
                        part.width=length(part.axis)*.64;
                    }
                }
                return b;
            }
            if(woody(p.kind))return attach(*orchard.trees.at(orchard.keys.at(i)),species,p.seed,style);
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
