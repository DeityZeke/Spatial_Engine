#pragma once
// C3: serial, in-process experiment for replaceable public state. No
// simulation calls or durable events. A publish sees one closed source cut.
#include <array>
#include <chrono>
#include <cmath>
#include <compare>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <vector>

namespace spatial::examples::observation {
using Version=std::uint64_t;
using Clock=std::chrono::steady_clock;
inline double elapsed(Clock::time_point t) {
    return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}
struct Cell {
    int x,z;
    auto operator<=>(const Cell &) const=default;
};
struct View {
    Cell centre;
    bool appearance=true;
    auto operator<=>(const View &) const=default;
};
struct Record {
    Version id,revision;
    double x,y,z;
    unsigned appearance;
    bool operator==(const Record &) const=default;
};
using Page=std::vector<Record>;
using Body=std::shared_ptr<const Page>;
enum class Mode { direct,dirty,regional,vector };
struct Stats {
    double regionalUs{},reconcileUs{},sourceUs{},payloadUs{};
    size_t selections{},slots{},plans{},projected{},recoveries{},delivered{},copied{},blocked{},quiet{};
};

// Sparse synthetic producer. Engine replays feed accepted public transforms
// here by value. The address space is fully known for this fixture. A missing
// source is empty. A recreated one gets a fresh version, even if IDs match.
class Sources {
    friend class Publisher;
    struct Source {
        Version version{};
        Page rows;
        mutable std::array<Body,2> prepared;
    };
    struct Location {Cell cell; size_t index;};
    std::map<Version,Location> directory;
    std::map<Cell,Source> cells;
    Version revision{};
    void touch(Source &s) {
        s.version=++revision;
        s.prepared={};
    }
public:
    static constexpr size_t maxPerCell=1024;
    size_t size() const {return directory.size();}
    void remove(Version id) {
        auto [cell,index]=directory.at(id);
        auto &s=cells.at(cell);
        s.rows[index]=s.rows.back();
        directory.at(s.rows[index].id).index=index;
        s.rows.pop_back();
        directory.erase(id);
        if(s.rows.empty()) {
            cells.erase(cell);
            ++revision;
        }
        else touch(s);
    }
    void put(Record r) {
        if(!r.id || !r.revision || !std::isfinite(r.y) ||
           !(std::abs(r.x)<=1.e9 && std::abs(r.z)<=1.e9))
            throw std::invalid_argument("invalid observation input");
        Cell cell{int(std::floor(r.x/16)),int(std::floor(r.z/16))};
        auto it=directory.find(r.id);
        if(it==directory.end() || it->second.cell!=cell) {
            auto dest=cells.find(cell);
            if(dest!=cells.end() && dest->second.rows.size()>=maxPerCell)
                throw std::length_error("observation cell full");
        }
        if(it!=directory.end()) {
            auto [old,i]=it->second;
            auto &s=cells.at(old);
            if(r.revision<=s.rows[i].revision) throw std::invalid_argument("stale transform");
            if(old==cell) {
                s.rows[i]=r;
                touch(s);
                return;
            }
            remove(r.id);
        }
        auto &s=cells[cell];
        directory.emplace(r.id,Location{cell,s.rows.size()});
        s.rows.push_back(r);
        touch(s);
    }
};

class Publisher {
    using Source=Sources::Source;
    using Route=std::vector<const Source *>;
    struct Selection {View view;std::vector<Version> versions;};
    using Target=std::shared_ptr<const Selection>;
    struct Patch {size_t slot; Body body;};
    struct Plan {
        Target target;
        std::vector<Patch> pages;
    };
    struct Reader {
        std::vector<Page> applied;
        std::optional<View> view;
        Version confirmed{},offered{},acceptedRevision{},pendingRevision{};
        std::shared_ptr<const Plan> pending;
        Target local;                          // per-reader controls
        std::weak_ptr<const Selection> cursor; // CxC, no history pin
    };
    const Sources &sources;
    Mode mode;
    int radius;
    Version sequence{};
    std::vector<Reader> readers;
    using Regions=std::map<View,Target>;
    std::array<Regions,4> history;

    Route route(Cell centre) const {
        Route result;
        result.reserve((radius*2+1)*(radius*2+1));
        for(int z=-radius;z<=radius;++z) for(int x=-radius;x<=radius;++x) {
            auto found=sources.cells.find({centre.x+x,centre.z+z});
            result.push_back(found==sources.cells.end()?nullptr:&found->second);
        }
        return result;
    }
    Target select(View view,const Route &route,Stats &out) const {
        auto target=std::make_shared<Selection>();
        target->view=view;
        target->versions.reserve(route.size());
        for(auto s:route) target->versions.push_back(s?s->version:0);
        ++out.selections;
        out.slots+=route.size();
        return target;
    }
    Body prepare(const Source &s,bool appearance,Stats &out) const {
        auto &cached=s.prepared[appearance];
        if(mode!=Mode::direct && cached) return cached;
        auto page=std::make_shared<Page>(s.rows);
        if(!appearance) for(auto &r:*page) r.appearance=0;
        out.projected+=page->size();
        if(mode!=Mode::direct) cached=page;
        return page;
    }
public:
    Publisher(const Sources &world,Mode policy,size_t count,int r=2)
        :sources(world),mode(policy),radius(r),readers(count) {
        if(r<0 || r>4) throw std::invalid_argument("observation radius");
        for(auto &reader:readers) reader.applied.resize((2*r+1)*(2*r+1));
    }
    Version confirmed(size_t i) const {return readers.at(i).confirmed;}
    Version pending(size_t i) const {return readers.at(i).offered;}
    std::optional<View> view(size_t i) const {return readers.at(i).view;}
    std::span<const Page> pages(size_t i) const {return readers.at(i).applied;}

    // Absent request means no sampling opportunity. A slow reader has at
    // most one outstanding offer. Only deliver() advances confirmed state.
    void publish(std::span<const std::optional<View>> requests,Stats &out) {
        if(requests.size()!=readers.size()) throw std::invalid_argument("reader count");
        for(auto &v:requests) if(v && (v->centre.x < -100000000 || v->centre.x>100000000 ||
                                      v->centre.z < -100000000 || v->centre.z>100000000))
            throw std::invalid_argument("observer centre");
        auto t=Clock::now();
        ++sequence;
        auto &current=history[mode==Mode::vector?sequence%history.size():0];
        current.clear();
        // Even independent controls share address resolution. Only live
        // requests contribute. No cached source pointer escapes this cut.
        std::map<Cell,Route> routes;
        struct Request {Reader *reader; const Route *route; Target target;};
        std::vector<Request> batch;
        batch.reserve(readers.size());
        for(size_t i=0;i<readers.size();++i) if(requests[i]) {
            auto &reader=readers[i];
            if(reader.pending) {++out.blocked; continue;}
            View v=*requests[i];
            if(reader.acceptedRevision==sources.revision && reader.view==v) {
                ++out.quiet;
                continue;
            }
            auto [it,created]=routes.try_emplace(v.centre);
            if(created) it->second=route(v.centre);
            auto &slots=it->second;
            if(mode==Mode::regional || mode==Mode::vector) {
                auto &shared=current[v];
                if(!shared) shared=select(v,slots,out);
                batch.push_back({&reader,&slots,shared});
            } else batch.push_back({&reader,&slots,select(v,slots,out)});
        }
        out.regionalUs+=elapsed(t);
        t=Clock::now();
        // Compatible cohorts must agree on both ends, including profile
        // and previous location. An expired cursor requires a full roster.
        std::map<std::pair<Target,Target>,std::shared_ptr<Plan>> cohorts;
        struct Job {std::shared_ptr<Plan> plan; const Route *route;};
        std::vector<Job> jobs;
        std::vector<std::shared_ptr<Plan>> assignments;
        for(auto &[reader,slots,to]:batch) {
            auto from=mode==Mode::vector?reader->cursor.lock():reader->local;
            if(!from && reader->confirmed) ++out.recoveries;
            if(from && from->view!=to->view) from.reset(); // full on profile or location change
            if(mode==Mode::vector) {
                auto &shared=cohorts[{from,to}];
                if(shared) {assignments.push_back(shared); continue;}
                shared=std::make_shared<Plan>();
                assignments.push_back(shared);
            } else assignments.push_back(std::make_shared<Plan>());
            auto plan=assignments.back();
            plan->target=to;
            for(size_t k=0;k<slots->size();++k)
                if(!from || from->versions[k]!=to->versions[k]) plan->pages.push_back({k,{}});
            jobs.push_back({plan,slots});
        }
        out.plans+=jobs.size();
        out.reconcileUs+=elapsed(t);
        t=Clock::now();
        for(auto &[plan,slots]:jobs) for(auto &p:plan->pages)
            if(auto s=(*slots)[p.slot]) p.body=prepare(*s,plan->target->view.appearance,out);
        out.sourceUs+=elapsed(t);
        t=Clock::now();
        for(size_t i=0;i<batch.size();++i) {
            auto &reader=*batch[i].reader;
            reader.pending=assignments[i];
            reader.offered=sequence;
            reader.pendingRevision=sources.revision;
        }
        out.payloadUs+=elapsed(t);
    }

    bool deliver(size_t i,Version offer,Stats &out) {
        auto &reader=readers.at(i);
        if(!reader.pending || reader.offered!=offer) return false;
        auto &plan=*reader.pending;
        // Reserve first. No partial migration can be observed. The second
        // pass only copies trivially copyable records into existing capacity.
        for(auto &p:plan.pages) if(p.body) reader.applied[p.slot].reserve(p.body->size());
        for(auto &p:plan.pages) {
            auto &page=reader.applied[p.slot];
            page.clear();
            if(p.body) page.insert(page.end(),p.body->begin(),p.body->end());
            out.copied+=page.size();
        }
        reader.view=plan.target->view;
        if(mode==Mode::vector) reader.cursor=plan.target;
        else reader.local=plan.target;
        reader.confirmed=offer;
        reader.acceptedRevision=reader.pendingRevision;
        reader.offered=0;
        reader.pending.reset();
        ++out.delivered;
        return true;
    }

    // Diagnostic walk outside timed steps. Include each shared allocation
    // once. Exclude producer records, scratch, control blocks and map links.
    struct Storage {size_t history{},prepared{},pending{},readers{},selections{};};
    Storage storage() const {
        Storage bytes;
        std::set<const Selection *> counted;
        auto add=[&](const Target &t) {
            if(t && counted.insert(t.get()).second)
                bytes.history+=sizeof(Selection)+t->versions.capacity()*sizeof(Version);
        };
        for(auto &region:history) for(auto &[v,target]:region) add(target);
        std::set<const Page *> pages;
        auto count=[&](const Body &b) {
            if(b && pages.insert(b.get()).second) bytes.prepared+=sizeof(Page)+b->capacity()*sizeof(Record);
        };
        for(auto &[cell,s]:sources.cells) for(auto &b:s.prepared) count(b);
        std::set<const Plan *> plans;
        for(auto &reader:readers) {
            bytes.readers+=sizeof(Reader)+reader.applied.capacity()*sizeof(Page);
            for(auto &p:reader.applied) bytes.readers+=p.capacity()*sizeof(Record);
            add(reader.local);
            if(auto &plan=reader.pending;plan && plans.insert(plan.get()).second) {
                add(plan->target);
                bytes.pending+=sizeof(Plan)+plan->pages.capacity()*sizeof(Patch);
                for(auto &p:plan->pages) count(p.body);
            }
        }
        bytes.selections=counted.size();
        return bytes;
    }
};
} // namespace spatial::examples::observation
