#include "sculpted.hpp"
#include "authored_scene.hpp"
#include <chrono>
#include <iostream>
#include <fstream>
#include <numbers>
#include <source_location>

using namespace clearing;
using namespace clearing::botany;
using Clock=std::chrono::steady_clock;
static void check(bool ok,std::source_location where=std::source_location::current()){
    if(!ok)throw std::runtime_error("Failed orchard check at line "+std::to_string(where.line()));
}
static double elapsed(Clock::time_point a){
    return std::chrono::duration<double,std::milli>(Clock::now()-a).count();
}
int main()try{
    auto folder=shared::AuthoredScene::folder();
    auto begin=Clock::now();
    auto kit=Kit::load(folder/"parts");
    std::cout<<"kit read/section ms "<<elapsed(begin)<<"\n";
    for(unsigned i=0;i<5;i++){
        std::cout<<files[i]<<" bytes "<<kit->filesData[i].size()<<" widths";
        for(auto w:kit->outline[i].span){check(w>=0 && w<=1.001);std::cout<<" "<<w;}
        std::cout<<"\n";
    }
    std::ifstream file(folder/"leaves.plan");
    auto g=Garden::read(std::string(std::istreambuf_iterator<char>(file),{}));
    std::ifstream example(folder/"orchard.plan");
    std::string packaged(std::istreambuf_iterator<char>(example),{});
    unsigned choice=0;
    auto text=kit->save(g,0);
    check(text==packaged);
    Garden restored;
    auto copy=Kit::read(text,restored,choice);
    check(copy->filesData==kit->filesData && copy->save(restored,choice)==text);
    auto changed=kit->filesData;
    changed[0]=changed[1];
    Kit shelf(changed);
    check(copy->outline[0].span!=shelf.outline[0].span);
    check(copy->save(restored,choice)==text);
    auto small=Prepared(g,false,true);
    check(small.words==Prepared(restored,false,true).words);
    std::cout<<"small B "<<small.words.size()*4<<" components "<<small.components<<" nodes "<<small.nodes<<"\n";
    auto reject=[&](std::string bad){
        try{Kit::read(bad,restored,choice);}catch(const std::exception &){return;}
        check(false);
    };
    reject("GARDEN3"+text.substr(7));reject(text+" bad");reject(text.substr(0,text.size()/2));
    begin=Clock::now();
    Orchard model(g,kit,0,false,false,{});
    std::cout<<"draft ms "<<elapsed(begin)<<" bytes "<<model.words.size()*4<<" capacity bytes "<<model.words.capacity()*4
             <<" package bytes "<<text.size()<<" trees "<<model.trees.size()<<" banks "<<model.sprays.size()<<"\n";
    check(model.words[0]==6 && model.trees.size()==3 && model.sprays.size()==3);
    for(unsigned i=0;i<6;++i){
        unsigned base=166+10*i;
        auto &p=g.plants[i<3?i:9];
        auto f=[&](unsigned j){return std::bit_cast<float>(model.words[base+j]);};
        check(model.words[base+9]==p.id);
        if(i<4){
            for(unsigned a=0;a<3;++a)check(std::abs(f(a)-p.position()[a])<.00001);
            check(std::abs(f(3)-p.size*.01/16.*(i==3?.185:1.))<.000001);
        }else check(model.words[base+8]==model.words[166+8]);
    }
    auto &old=forest::library();
    for(auto &[key,m]:model.trees){
        auto [kind,seed,bare]=key;
        auto &s=m->report;
        auto &ref=old.report[kind];
        check(s.wood==ref.wood && s.leaves==ref.leaves && s.shaped==ref.shaped);
        auto &w=m->words;
        unsigned count=0,branches=0,leaders=0,roots=0,twigs=0;
        for(auto &b:m->source){
            check(b.parent<=count && (b.parent!=0)==(count!=0) && b.socket>=0 && b.socket<=1);
            if(b.parent){
                auto &p=m->source[b.parent-1];
                auto gap=length(b.start-(p.start+(p.end-p.start)*b.socket));
                check(gap<(b.role==forest::Bough::root?p.radius:1.e-6));
            }
            branches+=b.role==forest::Bough::limb;
            roots+=b.role==forest::Bough::root;
            leaders+=b.role==forest::Bough::leader;
            twigs+=b.role==forest::Bough::twig;
            ++count;
        }
        check(int(count)==s.limbs+s.sprays && roots==22 && leaders==(kind==forest::pine?29:13));
        // Independent production packet comparison, ignoring relocations
        // and translating local incision indices to their actual tiles.
        int minX=160,maxX=0,minY=224,maxY=0;
        for(unsigned i=0;i<11200;++i){
            auto a=w[w[kind]+i],b=old.words[old.words[kind]+i];
            check(bool(a)==bool(b));
            if(!a)continue;
            for(unsigned j=0;j<512;++j){
                auto x=w[a+j],y=old.words[b+j];
                if(forest::carved(x)){
                    check(forest::carved(y));
                    for(unsigned k=0;k<forest::barkStride;k++)check(w[w[forest::barkBase]+((x>>12)-1)*33+k]==
                        old.words[old.words[forest::barkBase]+((y>>12)-1)*33+k]);
                }else check(x==y);
                if((x>>18)&255 && !forest::carved(x)){
                    int px=int(i%20*8+j%8),py=int(i/400*8+j/64);
                    minX=std::min(minX,px);maxX=std::max(maxX,px);
                    minY=std::min(minY,py);maxY=std::max(maxY,py);
                }
            }
        }
        std::cout<<forest::names[kind]<<" nominal m height "<<(s.top-12)/16.<<" crown X "<<(maxX-minX+1)/16.
                 <<" crown Y "<<(maxY-minY+1)/16.<<" leader base diameter "<<m->source[0].radius/8.
                 <<" leaders roots limbs twigs buds "<<leaders<<" "<<roots<<" "<<branches<<" "<<twigs<<" "<<s.sprays
                 <<" cells wood leaf "<<s.wood<<" "<<s.leaves<<" hierarchy B "<<count*sizeof(forest::Bough)
                 <<" prepared B "<<w.size()*4<<" relief B "<<m->reliefBytes<<" field scratch B "<<m->fieldBytes
                 <<" ms source field pack relief "<<m->sourceMs<<" "<<m->fieldMs<<" "<<m->packMs<<" "<<m->carveMs<<"\n";
    }
    for(auto &[bank,s]:model.sprays){
        auto [kind,profile]=bank;
        begin=Clock::now();
        auto repeat=forest::arrange(forest::Species(kind),kit->outline[profile]);
        auto ms=elapsed(begin);
        check(s->words==repeat.words && s->words.size()==8*forest::sprayStride);
        unsigned twigs=0;
        double total=0,width=0;
        for(unsigned i=0;i<s->source.size();++i){
            auto &a=s->source[i];
            if(!a.parent){++twigs;continue;}
            check(a.parent<=i && std::abs(dot(a.axis,a.span))<1.e-6);
            auto &twig=s->source[a.parent-1];
            check(!twig.parent && length(cross(a.socket-twig.socket,twig.axis))<1.e-6);
            total+=a.length;width+=2*a.width;
        }
        auto n=s->source.size()-twigs;
        check(twigs==64 && n>0);
        std::cout<<files[profile]<<" twigs "<<twigs<<" blades "<<n<<" pruned "<<s->pruned
                 <<" mean mm length width "<<total*1000/(128*n)<<" "<<width*1000/(128*n)
                 <<" records B "<<sizeof(forest::Shoot)*s->source.size()<<" prepared B "<<s->words.size()*4<<" ms "<<ms<<"\n";
    }
    check(Orchard(restored,copy,choice,false,false,{}).words==model.words);
    for(unsigned n:{1u,10u,20u,2u}){
        Garden group;
        for(unsigned i=0;i<n;i++)group.plants.push_back({i+1,oak,133+(n==2?i:0),80+i,i*10,500+int(i)});
        begin=Clock::now();
        Orchard batch(group,kit,0,false,false,model);
        auto ms=elapsed(begin);
        check(batch.trees.size()==(n==2?2:1) && batch.sprays.size()==1);
        if(n==2)check(batch.trees.begin()->second->words!=batch.trees.rbegin()->second->words);
        check(batch.words[0]==n);
        for(unsigned i=0;i<n;++i){
            unsigned base=166+10*i;
            check(batch.words[base+9]==i+1);
            auto f=[&](unsigned j){return std::bit_cast<float>(batch.words[base+j]);};
            check(std::abs(f(3)-(80+i)*.01/16.)<.000001);
            check(std::abs(f(4)-std::cos(i*std::numbers::pi/18))<.000001);
            check(std::abs(f(5)+std::sin(i*std::numbers::pi/18))<.000001);
            auto tree=batch.words[base+8];
            check(tree+batch.words.at(tree+forest::sprayBase)==batch.words[174]+batch.words.at(batch.words[174]+forest::sprayBase));
        }
        std::cout<<"oak "<<n<<" trees "<<batch.trees.size()<<" banks "<<batch.sprays.size()<<" bytes "<<batch.words.size()*4<<" cached compose ms "<<ms<<"\n";
    }
    check(Orchard(g,kit,2,false,false,model).words!=model.words);
    check(Orchard(g,kit,0,true,false,model).sprays.empty());
    std::cout<<"Orchard checks passed\n";
}catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
