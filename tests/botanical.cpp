#include "botanical.hpp"
#include "forest.hpp"
#include "authored_scene.hpp"
#include <chrono>
#include <iostream>
#include <set>
#include <fstream>
#include <source_location>
using namespace clearing::botany;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location line=std::source_location::current()){
    if(!ok)throw std::runtime_error("botanical check failed at "+std::to_string(line.line()));
}
template<class F> double timed(F run){
    auto start=Clock::now();
    run();
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void verify(const Specimen &s,const Prepared::Words &w){
    std::vector<Vec> origin;
    for(auto &p:s.source){
        check(p.parent<=origin.size() && (origin.empty()==(p.parent==0)));
        Vec a{};
        if(p.parent){
            size_t i=p.parent-1;
            a=origin[i]*(1-p.socket)+(origin[i]+s.source[i].axis)*p.socket;
        }
        origin.push_back(a);
        check(p.socket>=0 && p.socket<=1 && p.width>0 && p.depth>0 && p.taper>=0 && p.taper<=1);
    }
    auto real=[&](unsigned i){return double(std::bit_cast<float>(w.at(i)));};
    auto vec=[&](unsigned i){return Vec{real(i),real(i+1),real(i+2)};};
    auto n=w.at(0);
    std::set<unsigned> seen;
    for(unsigned i=0;i<n;++i){
        unsigned a=2+8*i,span=w.at(a+7);
        check(w[a+3]>i && w[a+3]<=n);
        auto low=vec(a),high=vec(a+4);
        for(unsigned j=0;j<span%8;++j){
            unsigned b=2+n*8+(span/8+j)*16;
            unsigned id=w.at(b+14);
            check(seen.insert(id).second);
            auto &p=s.source.at(id-1);
            check(p.parent==w[b+15] && (w[b+3]>>24)==p.role);
            check(length(vec(b)-origin[id-1])<.000003);
            check(length(vec(b+4)*real(b+7)-p.axis)<.000003);
            check(length(vec(b+8)-p.right)<.000001);
            check(std::abs(real(b+11)-p.width)<.000001 && std::abs(real(b+12)-p.depth)<.000001);
            for(auto point:{origin[id-1],origin[id-1]+p.axis})
                for(int k=0;k<3;++k)check(point[k]>=low[k] && point[k]<=high[k]);
        }
    }
    check(seen.size()==s.source.size());
}
int main()try{
    auto path=clearing::shared::AuthoredScene::folder()/"leaves.plan";
    std::ifstream input(path);
    Garden g=Garden::read(std::string(std::istreambuf_iterator<char>(input),{}));
    check(Garden::read(g.encode()).plants==g.plants);
    auto packet=Prepared(g);
    check(packet.words==Prepared(Garden::read(g.encode())).words && packet.definitions==kinds);
    check(Prepared(g,true).components<packet.components);
    std::cout<<"garden ids "<<g.plants.size()<<" definitions "<<packet.definitions<<" parts "<<packet.components
             <<" nodes "<<packet.nodes<<" GPU bytes "<<packet.words.size()*4<<" recipe bytes "<<g.encode().size()<<"\n";
    std::set<unsigned> all;
    for(auto &p:g.plants){
        Specimen s;
        Prepared::Words words;
        double build=0,pack=0;
        for(int i=0;i<10;++i){
            build+=timed([&]{s=Specimen::grow(p.kind,p.seed);});
            pack+=timed([&]{words=Prepared::pack(s);});
        }
        verify(s,words);
        check(s.source==Specimen::grow(p.kind,p.seed).source);
        check(s.source!=Specimen::grow(p.kind,p.seed+1).source);
        double depth=1.;
        for(auto &a:s.source){all.insert(a.role);depth=std::min(depth,a.depth);}
        auto f=[&](int i){return std::bit_cast<float>(words[i]);};
        std::cout<<names[p.kind]<<" seed "<<p.seed<<" size "<<p.size<<" count "<<s.source.size()
            <<" height bound "<<(f(7)-f(3))*.01*p.size<<" thinnest mm "<<20*depth*p.size
            <<" source bytes "<<sizeof(Part)*s.source.size()<<" prepared bytes "<<words.size()*4
            <<" generation us "<<build/10<<" prepare us "<<pack/10<<"\n";
    }
    check(all.size()==roles);
    auto bad=[](auto fn){try{fn();}catch(const std::invalid_argument &){return;}throw std::runtime_error("Accepted invalid input");};
    bad([&]{auto b=g;b.plants[2].id=b.plants[0].id;Prepared test(b);});
    bad([&]{auto b=g;b.plants[0].size=0;b.validate();});
    bad([&]{auto b=g;b.plants[0].seed=0;b.validate();});
    bad([&]{Garden::read(g.encode()+" extra");});
    bad([&]{auto s=Specimen::grow(0,1);s.source[1].parent=2;Prepared::pack(s);});
    bad([&]{Garden b;for(unsigned i=1;i<=10;++i)b.plants.push_back({i,pine,i,100,0,500+int(i)});Prepared test(b);});
    for(unsigned amount:{1u,10u,20u}){
        Garden repeated;
        for(unsigned i=1;i<=amount;++i)repeated.plants.push_back({i,oak,133,88,i*5,500+int(i)});
        auto v=Prepared(repeated);
        check(v.definitions==1 && v.words.size()==1+8*amount+Prepared::pack(Specimen::grow(oak,133)).size());
        for(unsigned i=0;i<amount;++i)check(v.words[1+i*8+6]==1+8*amount && v.words[1+i*8+7]==i+1);
        double us=timed([&]{for(int pass=0;pass<10;++pass)check(Prepared(repeated).words==v.words);});
        std::cout<<"shared oak x"<<amount<<" packet bytes "<<v.words.size()*4<<" build/check us "<<us/10<<"\n";
    }
    double first=timed([]{(void)clearing::forest::library();});
    auto &old=clearing::forest::library();
    std::cout<<"existing forest bytes "<<old.words.size()*4<<" build us "<<first<<"\n";
    for(auto k:{clearing::forest::oak,clearing::forest::pine,clearing::forest::birch}){
        auto r=old.report[k];
        std::cout<<clearing::forest::names[k]<<" limbs "<<r.limbs<<" sprays "<<r.sprays<<" blocks "<<r.blocks
                 <<" envelope bytes "<<4*(11200+512*r.blocks)<<"\n";
    }
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
