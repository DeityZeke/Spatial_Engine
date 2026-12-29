#pragma once
#include "red_basin.hpp"
#include "rock_passage.hpp"

namespace formations {
// Example policy for one dry district. A stable owner on either side of
// the join. The small central web is a single shared, reversible cut.
class BasinSite {
    friend class BasinRead;
    static spatial::Strata::Layout layout(const spatial::Geology &g,unsigned side) {
        using spatial::Rock;
        auto l=redBasin(g,side);
        l.owner=0x52420001+side;
        l.beds={{-18,Rock::granite},{-11,Rock::clay},{-9.5,Rock::sand},{-7.5,Rock::sandstone},
                {-4.5,Rock::shale},{-3.75,Rock::sandstone},{1.,Rock::limestone},{1.625,Rock::shale},
                {1.875,Rock::sandstone},{5.,Rock::limestone},{6.,Rock::sandstone},
                {9.,Rock::shale},{9.75,Rock::sandstone},{14.,Rock::limestone},{16.,Rock::sandstone}};
        return l;
    }
    bool breached{};
    spatial::Revision revision=1;
public:
    static constexpr unsigned version=1;
    std::array<spatial::Strata,2> regions;
    spatial::RockPassage passage{{-96,0,672},18,1,
        spatial::RockPassage::Section::shoulder(3,6,1.5,5),
        spatial::RockPassage::Section::shoulder(1.5,4,1,2)};
    explicit BasinSite(const spatial::Geology &g)
        :regions{spatial::Strata(layout(g,0)),spatial::Strata(layout(g,1))} {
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
    bool toggle(spatial::Vec eye,std::optional<spatial::Vec> lamp) {
        auto blocked=[&](spatial::Vec p){return passage.inside(p,true) && !passage.inside(p,false);};
        if(revision==UINT64_MAX || (breached && (blocked(eye) || (lamp && blocked(*lamp)))))return false;
        ++revision;
        breached=!breached;
        return true;
    }
    spatial::Rock sample(spatial::Vec p) const {
        int i=side(p);
        if(i<0)return spatial::Rock::unknown;
        return passage.inside(p,breached)?spatial::Rock::air:regions[i].sample(p);
    }
    // Each chart supplies the pre-bore solids. The two original voids
    // reduce the baseline. Only the central web can become stock.
    spatial::Strata::Ledger retained(unsigned side) const {
        auto &s=regions.at(side);
        auto result=s.retained(),voids=passage.removed(s,false);
        auto web=breached?passage.removed(s,true):spatial::Strata::Ledger{};
        for(unsigned j=1;j<result.size();++j) {
            double amount=result[j].volume-voids[j].volume-web[j].volume;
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
        return locked(regions.at(region).layout(),knot);
    }
private:
    static bool locked(const spatial::Strata::Layout &l,unsigned knot) {
        size_t x=knot%l.x.size(),z=knot/l.x.size();
        if(!x || !z || x+1==l.x.size() || z+1==l.z.size())return true;
        return l.x[x+1]>-114 && l.x[x-1]<-78 && l.z[z+1]>669 && l.z[z-1]<675;
    }
public:
    spatial::save::Bytes checkpoint() const {
        spatial::records::Writer w;
        w.put(version);w.wide(revision);w.put(breached);
        for(auto &region:regions) {
            auto bytes=region.checkpoint();
            w.put(unsigned(bytes.size()));
            w.data.insert(w.data.end(),bytes.begin(),bytes.end());
        }
        spatial::records::seal(w);
        return std::move(w.data);
    }
    static BasinSite restore(const spatial::Geology &g,spatial::records::View data,bool reverse=false) {
        using namespace spatial;
        auto r=records::openChecked(data);
        records::valid(r.get()==version);
        BasinSite result(g);
        result.revision=r.wide();
        auto open=r.get();
        records::valid(result.revision && open==((result.revision-1)&1));
        result.breached=open!=0;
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
    bool open;
public:
    explicit BasinRead(const BasinSite &site)
        :saved{site.regions[0].checkpoint(),site.regions[1].checkpoint()},
         passage(site.passage),open(site.open()) {}
    void admit(const spatial::Geology &g,unsigned i) {
        auto &bytes=saved.at(i);
        auto next=spatial::Strata::restore(BasinSite::layout(g,i),bytes);
        for(auto &c:next.cuts())spatial::records::valid(!BasinSite::locked(next.layout(),c.knot));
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
        return passage.inside(p,open)?spatial::Rock::air:decoded[i]->sample(p);
    }
};
} // namespace formations
