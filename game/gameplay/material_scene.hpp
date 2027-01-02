#pragma once
#include "authored_scene.hpp"
#include "river_workshop.hpp"
#include <memory>
#include <map>

namespace clearing::shared {
// One protected workshop bay. Plans grant initial material exactly once.
// Views use local metres. Game actions take absolute Riverlands poses.
class MaterialScene {
public:
    using Id=std::uint64_t;
    using Path=std::filesystem::path;
    static constexpr unsigned capacity=6,maxCuts=8;
    static constexpr double height=.65;
    static constexpr Vec origin=RiverWorkshop::origin;
    enum class Material:unsigned {timber,iron,brass,ceramic,plant,
        granite,basalt,limestone,sandstone,slate,obsidian,marble,quartz,shale,ironOre,clay,sand,cloth,count};
    struct Stock {
        std::array<double,unsigned(Material::count)> cubicMetres{};
        double kg() const;
        bool operator==(const Stock &) const=default;
    };
    struct Placement {
        unsigned id{},definition{};
        double x{},z{};
        unsigned yaw{};
        bool operator==(const Placement &) const=default;
    };
    using Plan=std::vector<Placement>;
    struct Item {
        AuthoredScene::Instance pose{};
        std::vector<mvx::Key> cuts;
        double kg{};
        bool supported=true; // retractable plinth is present
        double speed{};       // signed vertical m/s
        unsigned ticks{};     // advancing steps since release, stops on contact
        unsigned releaseAt{}; // number of existing cuts when released
        double lossJ{};
        bool operator==(const Item &) const=default;
    };
    struct View {
        unsigned revision{};
        std::vector<Item> items;
        bool carrying{},waiting{};
        unsigned source{};
        double parcelKg{},storedKg{};
        bool operator==(const View &) const=default;
    };

    // Registration retains the measurements and recipe only. Acquire
    // immutable cells for the lifetime of a physical owner or display.
    struct Entry {
        std::string file;
        Box local;
        Vec focus;
        unsigned cells,scale,chunks;
    };
    struct Catalogue {
        std::vector<Entry> definitions;
        std::map<std::string,unsigned,std::less<>> byFile;
        Id revision{};
    };
    using Geometry=std::shared_ptr<const authored::Object>;
    static const Catalogue &library();
    static Geometry acquire(unsigned index);
    static unsigned resident();
    static constexpr unsigned workingChunks=4096;
    static void checkWorkingSet(const View &);

    static Id fingerprint();
    static Material binding(unsigned definition,unsigned palette);
    static double density(Material);
    static Plan defaults();
    static Plan readPlan(const Path &);
    static void savePlan(const Path &,const Plan &);
    static void validate(const Plan &);
    explicit MaterialScene(const Plan &);
    unsigned revision() const {return serial;}
    bool active() const;
    void advance();
    void leave(Id);
    Walker approach(unsigned index) const;
    bool blocks(Vec from,Vec to) const;
    static Box support(const Item &);
    static std::optional<AuthoredScene::Hit> target(const View &,const Walker &);
    bool cut(Id,const Walker &,unsigned expectedInstance);
    bool collect(Id,const Walker &);
    bool deliver(Id,const Walker &);
    bool release(const Walker &,unsigned expectedInstance,std::span<const Vec> eyes);
    View view(Id) const;
    static void writeView(records::Writer &,const View &);
    static View readView(records::Reader &);
    save::Bytes checkpoint() const;
    static MaterialScene restore(records::View);
    const Stock &delivered() const {return stored;}
    const Stock &outstanding() const {return parcel;}
    const Stock &remaining(unsigned index) const {return owners.at(index).remaining;}
private:
    struct Owner {
        Item item;
        Geometry cells;
        Stock remaining;
        unsigned feet{};
    };
    std::vector<Owner> owners;
    unsigned serial{},source{};
    Id carrier{}; // ephemeral claim. A save or disconnect leaves the parcel at source.
    Stock parcel,stored;
    // Removed cells remain attributed by instance ID and cut order.
    // Only the last cut on 'source' can be outstanding. All others
    // are deposited at the workshop salvage rack.
    static bool debit(Owner &,mvx::Key,Stock &);
    static void fall(Item &);
    static MaterialScene reconstruct(const View &);
};
} // namespace clearing::shared
