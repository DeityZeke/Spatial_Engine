#include "branch.hpp"
#include "authored_scene.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <source_location>

using namespace clearing;
using namespace clearing::botany;
using Clock=std::chrono::steady_clock;
void check(bool test,std::source_location at=std::source_location::current()){
    if(!test)throw std::runtime_error("branch check at "+std::to_string(at.line()));
}
double ms(Clock::time_point start){
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
void inspect(const Fine::Block &b){
    std::vector<Vec> starts;
    auto &src=b.shape.source;
    for(auto &p:src){
        check(p.parent<=starts.size() && p.socket>=0 && p.socket<=1);
        check(std::abs(length(p.right)-1)<1.e-7 && std::abs(dot(p.axis,p.right))<1.e-7);
        starts.push_back(p.parent?starts[p.parent-1]+src[p.parent-1].axis*p.socket:Vec{});
        if(p.taper<=-10)check(p.parent && p.taper>=-18);
        if(p.taper<0 && p.taper>=-5 && p.parent)check(src[p.parent-1].role<=stem);
    }
    auto &w=b.packed;
    auto f=[&](unsigned at){return std::bit_cast<float>(w.at(at));};
    auto v=[&](unsigned at){return Vec{f(at),f(at+1),f(at+2)};};
    check(w.size()==2+8*w[0]+16*w[1]);
    std::vector<int> seen(src.size());
    for(unsigned i=2+8*w[0];i<w.size();i+=16){
        unsigned id=w[i+14]-1;
        auto &p=src.at(id);
        check(!seen[id]++ && p.parent==w[i+15] && p.taper!=-9.);
        if(p.taper==0){check((p.role==disc || p.role==catkin) && f(i+13)==0);continue;}
        if(p.taper<0){
            check(length(v(i)-starts[id])<1.e-5 && p.taper==f(i+13));
            continue;
        }
        // Evaluate the packed clipping inequalities on independent circles
        // and the original axis, including both joints and the terminal cap.
        Vec a=v(i),z=v(i+4),x=v(i+8),y=cross(z,x);
        double l=f(i+7),r=f(i+11),end=f(i+13);
        check(l>0 && r>0 && end>0 && end<=1 && std::abs(end-p.taper)<1.e-6);
        for(int j=0;j<=8;++j){
            Vec point=starts[id]+p.axis*(j/8.);
            double along=dot(point-a,z)/l;
            check(along>=-1.e-4 && along<=1.0001 && length(cross(point-a,z))<2.e-6);
            double radius=r*std::lerp(1.,end,along);
            for(int k=0;k<16;++k){
                double phase=k*.392699081698724;
                auto radial=x*std::cos(phase)+y*std::sin(phase);
                auto support=std::max({std::abs(dot(radial,x)),std::abs(dot(radial,y)),
                    (std::abs(dot(radial,x))+std::abs(dot(radial,y)))/std::sqrt(2.)});
                check(radius>0 && support<=1.00001 && 1.083*support>1.);
            }
        }
    }
    for(unsigned i=0;i<src.size();++i)check(seen[i]==(src[i].taper!=-9));
}
void crownChecks(const Garden &g,const std::shared_ptr<Kit> &kit){
    Arrangement a{Study::tree};
    a.style.mature=true;
    auto begin=Clock::now();
    Orchard o(g,kit,0,false,false,{},true);
    auto wood=ms(begin);
    begin=Clock::now();
    Fine prepared(g,o,a,false,false,{});
    double cold=ms(begin);
    auto text=a.save(*kit,g);
    Arrangement restored;
    Garden loaded;
    auto read=restored.read(text,loaded);
    check(restored.style==a.style && restored.save(*read,loaded)==text);
    check(prepared.surfaceBytes && prepared.surfaceBytes==prepared.sprayBytes);
    size_t cache=0;
    for(auto &[key,b]:prepared.blocks){
        inspect(*b);
        if(std::get<0>(key)!=3)continue;
        auto &s=b->surface;
        check(s.size()==18+16384+8192 && s.front()==~0u);
        check(std::equal(s.begin()+2,s.begin()+10,b->packed.begin()+2));
        unsigned cells=0;
        for(auto i=18u;i<18+16384;++i)for(unsigned shift:{0u,16u}){
            auto v=(s[i]>>shift)&65535;
            if(v){
                auto cell=(i-18)*2+shift/16;
                check((v&0x1f00)!=0 && s[10+(v>>13)]);
                check((s.at(16402+cell/4)>>(8*(cell%4)))&255);
                ++cells;
            }
        }
        check(cells>100);
        cache+=(s.size()+b->packed.size())*4;
        std::cout<<"species "<<std::get<2>(key)<<" variant "<<std::get<1>(key)
                 <<" blades "<<(b->shape.source.size()-2-a.style.value[CrownStyle::forks])/2
                 <<" occupied "<<cells<<"\n";
    }
    a.style.prepared=false;
    begin=Clock::now();
    Fine direct(g,o,a,false,false,prepared);
    auto swap=ms(begin);
    check(direct.blocks==prepared.blocks && direct.reused==prepared.blocks.size() && !direct.surfaceBytes);
    std::cout<<"G1g wood B "<<o.words.size()*4<<" prepared fine B "<<prepared.packet.words.size()*4
             <<" direct fine B "<<direct.packet.words.size()*4<<" shoot cache B "<<cache
             <<" source part B "<<prepared.hierarchyBytes<<" field ms "<<wood<<" fine ms "<<cold
             <<" toggle ms "<<swap<<"\n";
    auto again=Fine(g,o,restored,false,false,direct);
    check(again.packet.words==prepared.packet.words);
    o.kit=read;
    auto reloaded=Fine(g,o,restored,false,false,prepared);
    check(reloaded.packet.words==prepared.packet.words && reloaded.reused+9==prepared.blocks.size());
    for(unsigned j=0;j<CrownStyle::dials;++j){
        auto bad=restored;
        bad.style.value[j]=CrownStyle::high[j]+1;
        try{bad.save(*kit,g);check(false);}catch(const std::invalid_argument &){}
    }
    try{restored.read("GARDEN3 2 1 141 2 110 100 40 5 100 0 0 0 0"+text.substr(text.find('\n')),loaded);check(false);}
    catch(const std::invalid_argument &){}
    check(loaded.plants==g.plants && restored.style.prepared);

    Garden one{{g.plants.front()}};
    a.study=Study::branch;
    Fine ref(one,o,a,false,false,{});
    // A repainted native file must affect the prepared image of the
    // attached shoots, even if outline, positions and file IDs all match.
    auto sources=read->filesData;
    auto changed=authored::decode(sources[0]);
    changed.palette.at(22)=0x795cbb;
    sources[0]=authored::serialize(changed);
    o.kit=std::make_shared<Kit>(std::move(sources));
    Fine painted(one,o,a,false,false,ref);
    for(auto &[key,b]:ref.blocks){
        auto &next=*painted.blocks.at(key);
        check(b->packed==next.packed);
        if(std::get<0>(key)==3)check(b->surface!=next.surface);
    }
    o.kit=read;
    auto less=a;
    less.style.value[CrownStyle::density]=20;
    Fine thin(one,o,less,false,false,ref);
    check(thin.packet.components<ref.packet.components);
    for(auto &[key,block]:ref.blocks)if(std::get<0>(key)!=3)
        check(block->shape.source==thin.blocks.at(key)->shape.source);
    Fine hidden(one,o,a,false,true,ref);
    check(hidden.packet.components<ref.packet.components && hidden.reused==3);
    for(unsigned i=0;i<CrownStyle::dials;++i){
        a.style.value[i]=CrownStyle::low[i];
        less.style.value[i]=CrownStyle::high[i];
    }
    for(auto q:{a,less})for(unsigned profile=1;profile<=5;++profile){
        q.pick=profile;
        Fine variant(one,o,q,false,false,{});
        check(variant.packet.components && variant.packet.words!=ref.packet.words);
    }
}
int main()try{
    auto folder=shared::AuthoredScene::folder();
    auto begin=Clock::now();
    auto kit=Kit::load(folder/"parts");
    std::cout<<"kit load ms "<<ms(begin)<<"\n";
    for(unsigned i=0;i<5;++i){
        auto &n=kit->native[i];
        auto source=authored::decode(kit->filesData[i]);
        auto image=source.display();
        check(std::equal(n.display.begin()+29,n.display.end(),image.words.begin(),image.words.end()));
        check(std::equal(n.display.begin()+4,n.display.begin()+29,source.paintFields.begin()));
        unsigned ridge=0;
        source.each([&](mvx::Key p,unsigned value){
            auto &w=n.display;
            unsigned base=29+w[29+7];
            unsigned chunk=w.at(base+256+(p[0]>>4)+w[33]*w[34]*(p[2]>>4));
            unsigned at=w.at(29+chunk+(p[0]&15)+16*p[1]+256*(p[2]&15));
            check((at&0x1ffffffu)==value);
            check(w.at(base+(at&4095))==source.palette.at(value&4095));
            if(p[1])++ridge;
        });
        if(!i)check(ridge && n.height==2);
        std::cout<<files[i]<<" MVX bytes "<<kit->filesData[i].size()<<" native bytes "<<n.display.size()*4
                 <<" cells "<<n.cells<<" raised "<<ridge<<"\n";
    }
    std::ifstream file(folder/"leaves.plan");
    auto garden=Garden::read(std::string(std::istreambuf_iterator<char>(file),{}));
    auto trial=[&](Garden g,Study study,bool verify){
        Arrangement a{study,0};
        auto then=Clock::now();
        Orchard o;
        if(study==Study::tree)o=Orchard(g,kit,0,false,false,{},true);
        else o.kit=kit;
        auto woodyMs=ms(then);
        then=Clock::now();
        Fine f(g,o,a,false,false,{});
        auto fineMs=ms(then);
        size_t woodBytes=o.words.size()*4,bytes=f.packet.words.size()*4;
        auto placements=32*f.packet.words[0]+(o.words.empty()?0:40*o.words[0]);
        std::cout<<"study "<<unsigned(study)<<" placements "<<g.plants.size()<<" trees "<<o.trees.size()
                 <<" definitions "<<f.blocks.size()<<" wood B "<<woodBytes<<" fine B "<<bytes<<" total "<<woodBytes+bytes
                 <<" native B "<<f.nativeBytes<<" shoot B "<<f.sprayBytes<<" placement B "<<placements
                 <<" source part B "<<f.hierarchyBytes<<" wood ms "<<woodyMs<<" fine ms "<<fineMs<<"\n";
        for(auto &[key,model]:o.trees){
            auto &m=*model;
            check(m.report.leaves==0 && m.source.size()==size_t(m.report.limbs+m.report.sprays));
            unsigned axes=0;
            for(unsigned i=0;i<m.source.size();++i){
                auto &b=m.source[i];
                check(b.parent<=i && b.socket>=0 && b.socket<=1);
                if(!b.parent || b.role==forest::Bough::root)continue;
                auto &parent=m.source[b.parent-1];
                check(length(parent.start+(parent.end-parent.start)*b.socket-b.start)<1.e-6);
                if(b.role==forest::Bough::spray){check(!parent.field);continue;}
                if(!b.field){++axes;check(b.radius>=b.tip && b.tip>0);}
                if(b.role!=forest::Bough::leader)check(b.radius<=std::lerp(parent.radius,parent.tip,b.socket)+1.e-6);
            }
            check(axes && m.reliefBytes && o.sprays.empty());
            std::cout<<"  species "<<std::get<0>(key)<<" continuous "<<axes<<" buds "<<m.report.sprays
                     <<" field B "<<m.words.size()*4<<" bark B "<<m.reliefBytes<<" scratch B "<<m.fieldBytes
                     <<" sockets B "<<sizeof(forest::Bough)*m.source.size()<<" source/field/pack/carve ms "
                     <<m.sourceMs<<" "<<m.fieldMs<<" "<<m.packMs<<" "<<m.carveMs<<"\n";
        }
        then=Clock::now();
        auto warm=o;
        if(study==Study::tree)warm=Orchard(g,kit,0,true,false,o,true);
        Fine repeat(g,warm,a,false,false,f);
        std::cout<<"warm copy+compose ms "<<ms(then)<<" reused "<<repeat.reused<<"\n";
        check(repeat.reused==f.blocks.size() && repeat.packet.words==f.packet.words && warm.words==o.words);
        if(!verify)return;
        for(auto &[key,block]:f.blocks)inspect(*block);
        auto text=a.save(*kit,g);
        Garden loaded;Arrangement restored;
        auto parts=restored.read(text,loaded);
        check(parts->filesData==kit->filesData && restored.save(*parts,loaded)==text);
        Orchard reconstructed;
        if(study==Study::tree)reconstructed=Orchard(loaded,parts,0,false,false,{},true);
        else reconstructed.kit=parts;
        check(reconstructed.words==o.words && Fine(loaded,reconstructed,restored,false,false,{}).packet.words==f.packet.words);
        for(auto invalid:{text.substr(0,60),"GARDEN3 2"+text.substr(9),text+"bad"}){
            try{restored.read(invalid,loaded);check(false);}catch(const std::invalid_argument &){}
            check(loaded.plants==g.plants);
        }
        if(study==Study::branch){
            auto h=Fine(g,o,a,false,true,f);
            check(h.packet.components<f.packet.components && h.reused==3);
            auto &w=h.packet.words;
            auto start=w[7];
            for(unsigned j=start+2+w[start]*8;j<w.size();j+=16){
                unsigned id=w[j+14];
                auto shape=Fine::reference(g.plants[0].seed);
                while(id){check(id!=4);id=shape.source.at(id-1).parent;}
            }
            a.pick=2;
            auto other=Fine(g,o,a,false,false,f);
            check(other.packet.words!=f.packet.words);
        }
    };
    for(auto study:{Study::branch,Study::tree})for(unsigned n:{1u,10u,2u}){
        Garden g;
        for(unsigned i=0;i<n;i++)g.plants.push_back({i+1,oak,133+(n==2?i:0),80+i,i*10,500+int(i)});
        trial(g,study,n==1);
    }
    trial(garden,Study::tree,true);
    crownChecks(garden,kit);
    std::cout<<"Fine branch checks passed\n";
}catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
