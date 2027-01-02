#include "sculpted.hpp"
#include <fstream>
#include <iomanip>

namespace clearing::botany {
namespace {
// Slice native clipped cells at mid-thickness. The periodic spray fitter
// supplies its own fold and bend. Only centred, contiguous blades qualify.
forest::Outline slice(const authored::Object &asset) {
    int length=0,width=0;
    asset.each([&](mvx::Key p,unsigned){
        require(p[0]>=0 && p[0]<64 && p[1]>=0 && p[1]<2 && p[2]>=0 && p[2]<32,"Blade outside 64 x 2 x 32");
        length=std::max(length,p[0]+1);width=std::max(width,p[2]+1);
    });
    require(length>=8 && width>=2 && width%2==0,"Expected even blade width and long axis X");
    auto image=asset.inspection();
    auto &w=image.words;
    forest::Outline result;
    for(int j=0;j<=32;++j) {
        double x=std::clamp(length*j/32.,.001,length-.001);
        int ix=int(x);
        double start=width,end=0;
        for(int z=0;z<width;++z){
            auto cell=asset.at({ix,0,z});
            if(!cell)continue;
            auto p=inspection::planes(w,cell);
            auto get=[&]{return double(std::bit_cast<float>(w.at(p++)));};
            double lo=-.5,hi=.5;
            for(unsigned count=w.at(p++);count;--count){
                double a=get();(void)get(); // mid-plane y = 0
                double c=get(),limit=get()-a*(x-ix-.5);
                if(c>0.)hi=std::min(hi,limit/c);
                else if(c<0.)lo=std::max(lo,limit/c);
                else if(limit<0.)hi=-1.;
            }
            if(hi<=lo)continue;
            require(end==0 || z+.5+lo<=end+.0001,"Split leaf section");
            start=std::min(start,z+.5+lo);end=z+.5+hi;
        }
        require(end>start && std::abs(start+end-width)<.001,"Leaf must span its centre line");
        result.span[j]=float((end-start)/width);
    }
    return result;
}
}
Kit::Kit(Sources data):filesData(std::move(data)){
    for(unsigned i=0;i<outline.size();++i){
        require(filesData[i].size()<=65536,"Oversized blade");
        auto asset=authored::decode(filesData[i]);
        outline[i]=slice(asset);
        auto &n=native[i];
        asset.each([&](mvx::Key p,unsigned){
            n.length=std::max(n.length,unsigned(p[0]+1));
            n.height=std::max(n.height,unsigned(p[1]+1));
            n.width=std::max(n.width,unsigned(p[2]+1));
            ++n.cells;
        });
        n.display={n.length,n.width,n.height,!asset.variation?1u:asset.field?asset.field:2u};
        n.display.insert(n.display.end(),asset.paintFields.begin(),asset.paintFields.end());
        auto image=asset.display();
        n.display.insert(n.display.end(),image.words.begin(),image.words.end());
    }
}
std::shared_ptr<Kit> Kit::load(const std::filesystem::path &parts) {
    Sources data;
    for(unsigned i=0;i<data.size();++i){
        auto path=parts/(std::string(files[i])+".mvx");
        require(std::filesystem::file_size(path)<=65536,"Oversized blade");
        std::ifstream f(path,std::ios::binary);
        data[i].assign(std::istreambuf_iterator<char>(f),{});
    }
    return std::make_shared<Kit>(std::move(data));
}
// Immutable source copies travel with the saved recipe, so edits to the
// shelf cannot silently change an old planting.
std::string Kit::save(const Garden &garden,unsigned choice)const{
    require(choice<=3,"Unknown blade");
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"GARDEN2 "<<choice<<'\n';
    for(auto &bytes:filesData){
        for(auto c:bytes)out<<"0123456789abcdef"[c>>4]<<"0123456789abcdef"[c&15];
        out<<'\n';
    }
    out<<garden.encode();
    return out.str();
}
std::shared_ptr<Kit> Kit::read(std::string text,Garden &garden,unsigned &choice){
    require(text.size()<=660000,"Oversized garden package");
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    std::string label;
    unsigned pick;
    require(input>>label>>pick && label=="GARDEN2" && pick<=3,"Invalid garden package");
    Sources data;
    for(auto &entry:data){
        std::string s;
        require(input>>s && s.size()<=131072 && !(s.size()%2),"Invalid blade length");
        auto digit=[](char c){
            if(c>='0' && c<='9')return c-'0';
            require(c>='a' && c<='f',"Invalid blade data");return c-'a'+10;
        };
        for(size_t j=0;j<s.size();j+=2)entry.push_back(uint8_t(16*digit(s[j])+digit(s[j+1])));
    }
    auto result=std::make_shared<Kit>(std::move(data));
    garden=Garden::read(std::string(std::istreambuf_iterator<char>(input),{}));
    choice=pick;return result;
}
Orchard::Orchard(const Garden &g,std::shared_ptr<const Kit> blades,unsigned choice,bool bare,
                 bool reference,const Orchard &previous,bool continuous):kit(std::move(blades)),hybrid(continuous){
    g.validate();require(kit && choice<=3,"Missing botanical parts");
    words.push_back(0);
    for(auto &outline:kit->outline)for(float span:outline.span)words.push_back(Prepared::real(span));
    auto first=words.size();
    unsigned count=0;
    for(auto &p:g.plants)if(woody(p.kind))count+=p.kind==hazel?3:1;
    words.resize(first+10*count);
    std::map<Key,unsigned> blocks;
    std::map<Bank,unsigned> patches;
    auto append=[&](const auto &data){
        require(words.size()+data.size()<=treeCapacity,"Crown preview full");
        unsigned offset=unsigned(words.size());
        words.insert(words.end(),data.begin(),data.end());
        return offset;
    };
    for(auto &p:g.plants){
        keys.push_back({});
        if(!woody(p.kind))continue;
        auto species=p.kind==pine?forest::pine:p.kind==birch?forest::birch:forest::oak;
        unsigned profile=choice?choice-1:p.kind==pine?2:p.kind==birch?1:0;
        unsigned seed=p.seed-(p.kind==oak?133u:132u+37*p.kind);
        Key key{species,seed,hybrid || bare};
        keys.back()=key;
        unsigned record=unsigned(first)+10*words[0]++;
        auto pos=p.position();
        for(unsigned i=0;i<3;++i)words[record+i]=Prepared::real(pos[i]);
        words[record+3]=Prepared::real(p.size*.01/16.*(p.kind==hazel?.185:1.));
        double angle=p.yaw*.017453292519943295;
        words[record+4]=Prepared::real(std::cos(angle));
        words[record+5]=Prepared::real(-std::sin(angle));
        words[record+6]=species;
        words[record+7]=110;
        words[record+9]=p.id;
        if(!reference && !blocks.contains(key)){
            auto old=previous.trees.find(key);
            auto model=previous.hybrid==hybrid && old!=previous.trees.end()?old->second:
                std::make_shared<forest::CrownModel>(forest::compose(species,seed,bare,hybrid));
            auto loc=blocks[key]=append(model->words);
            trees[key]=std::move(model);
            Bank bank{species,profile};
            if(!hybrid && !bare && !patches.contains(bank)){
                auto oldBank=previous.sprays.find(bank);
                auto spraysData=previous.kit==kit && oldBank!=previous.sprays.end()?oldBank->second:
                    std::make_shared<forest::Sprays>(forest::arrange(species,kit->outline[profile]));
                patches[bank]=append(spraysData->words);
                sprays[bank]=std::move(spraysData);
            }
            // treeRay expects a relative species table. The selected
            // eight patches can precede this block for a later seed.
            if(!hybrid && !bare)words[loc+forest::sprayBase]=patches.at(bank)-loc-8*species*forest::sprayStride;
        }
        if(!reference)words[record+8]=blocks.at(key);
        // One coppice stool has three displaced leaders sharing the same
        // woody preparation and planting ID. Rotate offsets with the root.
        if(p.kind==hazel)for(unsigned i=1;i<=2;++i){
            double a=angle+i*2.21,scale=p.size*.01;
            auto next=unsigned(first)+10*words[0]++;
            std::copy_n(words.begin()+record,10,words.begin()+next);
            words[next]=Prepared::real(pos.x+std::cos(a)*.34*scale);
            words[next+2]=Prepared::real(pos.z+std::sin(a)*.34*scale);
            words[next+3]=Prepared::real(scale*(i==1?.13:.15)/16.);
            words[next+4]=Prepared::real(std::cos(a));
            words[next+5]=Prepared::real(-std::sin(a));
        }
    }
}
}
