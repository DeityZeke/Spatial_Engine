#pragma once
#include "botanical.hpp"
#include "orchard.hpp"
#include "authored.hpp"
#include <memory>

namespace clearing::botany {
constexpr unsigned treeCapacity=4500000; // extra words reserved only by Studio
inline constexpr const char *files[]{"lobed","serrate","quill","cupped","rush"};
using Sources=std::array<mvx::Bytes,5>;
struct Kit {
    Sources filesData;
    std::array<forest::Outline,5> outline;
    struct Native {
        unsigned length{},width{},height{},cells{};
        std::vector<unsigned> display;
    };
    std::array<Native,5> native;
    explicit Kit(Sources data);
    static std::shared_ptr<Kit> load(const std::filesystem::path &parts);
    std::string save(const Garden &,unsigned choice)const;
    static std::shared_ptr<Kit> read(std::string text,Garden &garden,unsigned &choice);
};
inline bool woody(unsigned kind){return kind<=birch || kind==hazel;}
enum class Study:unsigned {tree, branch, component};
// Revision 2 retains the native study and adds a shared presentation recipe.
struct CrownStyle {
    enum Dial {density,forks,spread,size,inclination,gaps,bend,dials};
    inline static constexpr const char *names[]{"Density %","Side shoots","Spread %","Leaf size %","Inclination deg","Bud gaps %","Bend %"};
    inline static constexpr unsigned low[]{20,0,75,70,0,0,0},high[]{140,3,135,130,75,40,150};
    inline static constexpr unsigned step[]{10,1,5,5,5,5,10};
    std::array<unsigned,dials> value{100,2,110,100,40,5,100};
    bool mature{},prepared=true;
    void validate()const{
        for(unsigned i=0;i<dials;++i)require(value[i]>=low[i] && value[i]<=high[i],"Invalid crown parameter");
    }
    bool operator==(const CrownStyle &)const=default;
};
struct Arrangement {
    Study study{};
    unsigned pick{},selected{};
    bool solo{};
    CrownStyle style{};
    std::string save(const Kit &,const Garden &)const;
    std::shared_ptr<Kit> read(std::string text,Garden &);
};
struct Orchard {
    using Key=std::tuple<unsigned,unsigned,bool>;
    using Bank=std::pair<unsigned,unsigned>;
    std::shared_ptr<const Kit> kit;
    bool hybrid{};
    std::map<Key,std::shared_ptr<const forest::CrownModel>> trees;
    std::map<Bank,std::shared_ptr<const forest::Sprays>> sprays;
    Prepared::Words words;
    std::vector<Key> keys;
    Orchard()=default;
    Orchard(const Garden &,std::shared_ptr<const Kit>,unsigned choice,bool bare,
            bool reference,const Orchard &previous,bool continuous=false);
};
}
