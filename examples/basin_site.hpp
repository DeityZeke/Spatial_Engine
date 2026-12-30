#pragma once
#include "red_basin.hpp"
#include "outcrop.hpp"
#include "strata_space.hpp"
#include <atomic>

namespace formations {
// A player tool, in quarter metres and signed eighth metres. Every
// setting crosses both owners and stays within the protected shoulders.
struct BasinCut {
    int width=12,height=16,lip=0,shift=0;
    bool round=false;
    bool operator==(const BasinCut &) const=default;
    int reach() const {return std::min({8,width-1,22-width});}
    bool valid() const {
        return width>=6 && width<=16 && height>=8 && height<=16 && lip>=0 && lip<=4 &&
               shift>=-reach() && shift<=reach();
    }
    double offset() const {return shift*.125;}
    double sill() const {return lip<3?lip*.5:.75;}
    double grade() const {return lip==3?.25:lip==4?-.25:0.;}
    spatial::RockPassage::Section section() const {
        spatial::records::valid(valid());
        return spatial::RockPassage::Section::shoulder(width*.125,height*.25,
            std::min(1.,width*.125),round?5:2);
    }
    unsigned code() const {
        spatial::records::valid(valid());
        return width|(height<<5)|(lip<<10)|((shift+8)<<13)|(unsigned(round)<<18);
    }
    static BasinCut decode(unsigned key) {
        BasinCut c{int(key&31),int((key>>5)&31),int((key>>10)&7),int((key>>13)&31)-8,bool(key&(1u<<18))};
        spatial::records::valid(c.code()==key);
        return c;
    }
};
// Example policy for one dry district. A stable owner on either side of
// the join. The small central web is a single shared, reversible cut.
class BasinSite {
    friend class BasinRead;
public:
    enum class Recipe : unsigned { original=1, vault=2, fitted=3, joined=4, outcrop=5, overlapping=6, wedge=7 };
    static constexpr unsigned version=unsigned(Recipe::wedge);
private:
    static spatial::Strata::Layout layout(const spatial::Geology &g,unsigned side,Recipe recipe) {
        using spatial::Rock;
        auto l=redBasin(g,side,recipe==Recipe::original);
        if(recipe>=Recipe::fitted && !side)fitEastMesa(l);
        if(recipe>=Recipe::joined && !side)joinTower(l);
        if(recipe>=Recipe::outcrop && !side)Outcrop::build(l);
        l.owner=0x52420001+side;
        l.beds={{-18,Rock::granite},{-11,Rock::clay},{-9.5,Rock::sand},{-7.5,Rock::sandstone},
                {-4.5,Rock::shale},{-3.75,Rock::sandstone},{1.,Rock::limestone},{1.625,Rock::shale},
                {1.875,Rock::sandstone},{5.,Rock::limestone},{6.,Rock::sandstone},
                {9.,Rock::shale},{9.75,Rock::sandstone},{14.,Rock::limestone},{16.,Rock::sandstone}};
        return l;
    }
    bool breached{};
    Recipe recipe;
    BasinCut shape;
    spatial::Revision revision=1;
    // Process-local publication identity. Copies can share a read until
    // either copy accepts a new edit. Never serialize this value.
    static uint64_t issue() {
        static std::atomic<uint64_t> next{1};
        return next.fetch_add(1,std::memory_order_relaxed);
    }
    uint64_t publication=issue();
    spatial::Excavation journal{Outcrop::bounds,512};
public:
    std::array<spatial::Strata,2> regions;
    spatial::RockPassage passage{{-96,0,672},18,1,
        spatial::RockPassage::Section::shoulder(3,6,1.5,5),
        spatial::RockPassage::Section::shoulder(1.5,4,1,2)};
    BasinSite(const spatial::Geology &g,bool legacy):BasinSite(g,legacy?Recipe::original:Recipe::wedge) {}
    explicit BasinSite(const spatial::Geology &g,Recipe r=Recipe::wedge)
        :recipe(r),regions{spatial::Strata(layout(g,0,r)),spatial::Strata(layout(g,1,r))} {
        auto &a=regions[0].layout(),&b=regions[1].layout();
        spatial::records::valid(a.x==b.x && a.z.back()==b.z.front());
        for(size_t i=0;i<a.x.size();++i) {
            auto &u=a.nodes[a.nodes.size()-a.x.size()+i],&v=b.nodes[i];
            spatial::records::valid(u.ground==v.ground && u.soffit==v.soffit && u.crest==v.crest);
        }
    }
    static int side(spatial::Vec p) {
        if(p.x< -160 || p.x>=-32 || p.z<608 || p.z>=736 || p.y< -18)return -1;
        return p.z<672?0:1;
    }
    bool open() const {return breached;}
    static spatial::SpaceRegion readSpace(const spatial::Strata &s,spatial::Box b,spatial::Revision revision,
                                          const spatial::CutSupport &cuts,const spatial::RockPassage &passage,bool breached) {
        auto r=spatial::measureSpace(s,b,revision,b.lo.z<672?&cuts:nullptr,&passage,breached);
        r.stamp.group=0x52420000;
        if(b.lo.z<672 && b.hi.z>672 && r.status==spatial::SpaceStatus::unavailable)
            r.status=spatial::SpaceStatus::unsupported;
        return r;
    }
    spatial::SpaceRegion space(spatial::Box b) const {
        unsigned i=b.lo.z>=672;
        return readSpace(regions[i],b,revision,journal.support(),passage,breached);
    }
    bool legacy() const {return recipe==Recipe::original;}
    bool fitted() const {return recipe>=Recipe::fitted;}
    bool joined() const {return recipe>=Recipe::joined;}
    bool outcrop() const {return recipe>=Recipe::outcrop;}
    bool overlapping() const {return recipe>=Recipe::overlapping;}
    bool wedges() const {return recipe>=Recipe::wedge;}
    bool wedgeAt(size_t i) const {return journal.wedgeAt(i);}
    const auto &scars() const {return journal.history();}
    const auto &chips() const {return journal.stock();}
    const auto &support() const {return journal.support().pages();}
    const auto &voids() const {return journal.support();}
    size_t supportCount() const {return voids().size();}
    size_t cutBytes() const {return journal.bytes();}
    auto strokeReceipt(size_t i) const {return journal.receipt(i);}
    auto lastReceipt() const {
        return scars().empty()?spatial::Strata::Ledger{}:strokeReceipt(scars().size()-1);
    }
    bool vacant(spatial::Vec p) const {return voids().contains(p);}
    bool restores(spatial::Vec p) const {
        return journal.restores(p) && spatial::Geology::solid(regions[0].sample(p));
    }
    unsigned strokeLimit() const {return overlapping()?Outcrop::historyLimit:Outcrop::capacity;}
    std::optional<spatial::StrataCell> preview(spatial::Box b,bool wedge=false) const {
        if(!outcrop() || (wedge && !wedges()) || !Outcrop::valid(b,overlapping()))return {};
        return journal.preview(regions[0],b,overlapping(),wedge);
    }
    bool carve(spatial::Revision expected,spatial::Box b,size_t maxBoxes=SIZE_MAX,bool wedge=false) {
        if(expected!=revision || revision==UINT64_MAX || scars().size()>=strokeLimit() ||
           !outcrop() || !Outcrop::valid(b,overlapping()))return false;
        if((wedge && !wedges()) || !journal.cut(regions[0],b,overlapping(),maxBoxes,wedge))return false;
        publication=issue();
        ++revision;
        return true;
    }
    bool mend(spatial::Revision expected) {
        if(expected!=revision || revision==UINT64_MAX || !journal.undo())return false;
        publication=issue();
        ++revision;
        return true;
    }
    BasinCut opening() const {return shape;}
    // A single accepted cut owns both ledger entries. Reject stale
    // proposals before changing geometry, revision or the cached receipt.
    spatial::Revision generation() const {return revision;}
    uint64_t publicationId() const {return publication;}
    bool excavate(spatial::Revision expected,BasinCut tool) {
        if(breached || revision!=expected || revision==UINT64_MAX || !tool.valid() ||
           (legacy() && tool!=BasinCut{}))return false;
        if(shape!=tool) {
            passage.cut=tool.section();
            passage.sill=tool.sill();
            passage.grade=tool.grade();
            passage.offset=tool.offset();
            shape=tool;
            cached.reset();
        }
        ++revision;
        breached=true;
        publication=issue();
        return true;
    }
    bool toggle(spatial::Vec eye,std::optional<spatial::Vec> lamp) {
        if(!breached)return excavate(revision,shape);
        auto blocked=[&](spatial::Vec p){return passage.inside(p,true) && !passage.inside(p,false);};
        if(revision==UINT64_MAX || blocked(eye) || (lamp && blocked(*lamp)))return false;
        ++revision;
        breached=false;
        publication=issue();
        return true;
    }
    spatial::Rock sample(spatial::Vec p) const {
        int i=side(p);
        if(i<0)return spatial::Rock::unknown;
        return vacant(p) || passage.inside(p,breached)?spatial::Rock::air:regions[i].sample(p);
    }
    // Each chart supplies the pre-bore solids. The two original voids
    // reduce the baseline. Only the central web can become stock.
    spatial::Strata::Ledger retained(unsigned side) const {
        auto &s=regions.at(side);
        auto result=s.retained(),voids=passage.removed(s,false);
        auto web=breached?passage.removed(s,true):spatial::Strata::Ledger{};
        for(unsigned j=1;j<result.size();++j) {
            double amount=result[j].volume-voids[j].volume-web[j].volume;
            if(!side)amount-=chips()[j].volume;
            spatial::records::valid(amount>=-1.e-9);
            result[j]=spatial::Geology::inventory(spatial::Rock(j),std::max(0.,amount));
        }
        return result;
    }
    spatial::Strata::Ledger stock() const {
        if(!breached)return {};
        if(cached)return *cached;
        spatial::Strata::Ledger result{};
        for(auto &s:regions) {
            auto cut=passage.removed(s,true);
            for(unsigned j=1;j<result.size();++j)
                result[j]=spatial::Geology::inventory(spatial::Rock(j),cut[j].volume+result[j].volume);
        }
        cached=result;
        return result;
    }
    spatial::Inventory receipt() const {
        return spatial::Strata::total(stock());
    }
private:
    // Protected knots keep the web unchanged across digs and replacements.
    mutable std::optional<spatial::Strata::Ledger> cached;
public:
    bool protectedKnot(unsigned region,unsigned knot) const {
        return locked(regions.at(region).layout(),knot,recipe);
    }
private:
    static bool locked(const spatial::Strata::Layout &l,unsigned knot,Recipe r) {
        size_t x=knot%l.x.size(),z=knot/l.x.size();
        if(!x || !z || x+1==l.x.size() || z+1==l.z.size())return true;
        if(r>=Recipe::outcrop && Outcrop::locked(l,knot))return true;
        return l.x[x+1]>-114 && l.x[x-1]<-78 && l.z[z+1]>669 && l.z[z-1]<675;
    }
public:
    spatial::save::Bytes checkpoint() const {
        spatial::records::Writer w;
        w.put(unsigned(recipe));w.wide(revision);w.put(breached);
        if(!legacy() && breached)w.put(shape.code());
        if(outcrop()) {
            w.put(unsigned(scars().size()));
            for(size_t i=0;i<scars().size();++i)Outcrop::write(w,scars()[i],wedgeAt(i));
        }
        for(auto &region:regions) {
            auto bytes=region.checkpoint();
            w.put(unsigned(bytes.size()));
            w.data.insert(w.data.end(),bytes.begin(),bytes.end());
        }
        spatial::records::seal(w);
        return std::move(w.data);
    }
    static BasinSite restore(const spatial::Geology &g,spatial::records::View data,bool reverse=false,bool playable=false) {
        using namespace spatial;
        auto r=records::openChecked(data);
        auto format=r.get();
        records::valid(format>=1 && format<=version);
        BasinSite result(g,Recipe(format));
        auto finalRevision=r.wide();
        auto open=r.get();
        records::valid(open<=1);
        auto tool=open && !result.legacy()?BasinCut::decode(r.get()):BasinCut{};
        unsigned count=result.outcrop()?r.get():0;
        records::valid(count<=result.strokeLimit() && (!playable || count<=Outcrop::playLimit) && finalRevision>count &&
                       open==((finalRevision-1-count)&1));
        result.revision=finalRevision-count;
        if(open) {
            --result.revision;
            records::valid(result.excavate(result.revision,tool));
        }
        // Coarse station edits touching the tool support are forbidden,
        // so the two logs commute. Recompute all material debits.
        for(unsigned i=0;i<count;++i) {
            bool wedge;
            auto box=Outcrop::read(r,wedge);
            records::valid(result.carve(result.revision,box,playable?Outcrop::boxLimit:SIZE_MAX,wedge));
        }
        std::array<records::View,2> recordsBySide{r.take(r.get()),r.take(r.get())};
        records::valid(r.rest.empty());
        for(unsigned j=0;j<2;++j) {
            unsigned side=j^unsigned(reverse);
            auto &s=result.regions[side];
            s=Strata::restore(s.layout(),recordsBySide[side]);
            for(auto &cut:s.cuts())records::valid(!result.protectedKnot(side,cut.knot));
        }
        return result;
    }
};

// Read a single accepted generation with either, both or neither chart
// decoded. Capture only on the owning thread between edits. The caller
// supplies the original generator on demand. A mismatch fails signature
// validation before any replacement can be observed.
class BasinRead {
    std::array<spatial::save::Bytes,2> saved;
    std::array<std::optional<spatial::Strata>,2> decoded;
    spatial::RockPassage passage;
    spatial::CutSupport cuts;
    bool open;
    spatial::Revision generation;
    BasinSite::Recipe recipe;
public:
    explicit BasinRead(const BasinSite &site)
        :saved{site.regions[0].checkpoint(),site.regions[1].checkpoint()},
         passage(site.passage),cuts(site.voids()),open(site.open()),generation(site.generation()),recipe(site.recipe) {}
    spatial::SpaceRegion space(spatial::Box b) const {
        unsigned i=b.lo.z>=672;
        if(!decoded[i]) {
            spatial::SpaceRegion r{};
            r.region=b;
            return r;
        }
        return BasinSite::readSpace(*decoded[i],b,generation,cuts,passage,open);
    }
    void admit(const spatial::Geology &g,unsigned i) {
        auto &bytes=saved.at(i);
        auto next=spatial::Strata::restore(BasinSite::layout(g,i,recipe),bytes);
        for(auto &c:next.cuts())spatial::records::valid(!BasinSite::locked(next.layout(),c.knot,recipe));
        decoded[i].emplace(std::move(next));
    }
    void retire(unsigned i) {decoded.at(i).reset();}
    size_t decodedBytes() const {
        size_t bytes=0;
        for(auto &s:decoded)if(s)bytes+=s->storageBytes();
        return bytes;
    }
    spatial::Rock sample(spatial::Vec p) const {
        auto i=BasinSite::side(p);
        if(i<0 || !decoded[i])return spatial::Rock::unknown;
        return cuts.contains(p) || passage.inside(p,open)?spatial::Rock::air:decoded[i]->sample(p);
    }
};
} // namespace formations
