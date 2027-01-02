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
struct Arrangement {
    Study study{};
    unsigned pick{},selected{};
    bool solo{};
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
