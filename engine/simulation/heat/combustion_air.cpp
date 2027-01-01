#include "combustion_air.hpp"
#include "changes.hpp"
#include <chrono>

namespace spatial {
namespace {
constexpr double cellVolume=.125,ambient=AirField::oxygen*cellVolume;
constexpr Vec axis[]={{.5,0,0},{0,.5,0},{0,0,.5}};
void require(bool ok) {
    if(!ok) throw std::invalid_argument("Invalid combustion air step");
}
// SharedAir's bounded world is nonnegative and at most 1024 tiles per axis.
unsigned key(Vec p) {
    return unsigned(2*p.x)|(unsigned(2*p.y)<<10)|(unsigned(2*p.z)<<20);
}
Vec centre(unsigned k) {
    return {.25+.5*(k&1023),.25+.5*((k>>10)&1023),.25+.5*(k>>20)};
}
SharedAir::Policy policy(SharedAir::Resolution movement,bool timings,size_t regionTiles,ThermalFlow::Solver solver,const TransportOptions &options) {
    SharedAir::Policy p;
    p.pitch=.5;
    p.halo=options.halo;
    p.extended=options.extended;
    p.regionTiles=regionTiles;
    p.solver=solver;
    p.persistent=true;
    p.movement=movement;
    p.timings=timings;
    return p;
}
void accumulate(FuelUse &sum,const FuelUse &v) {
    sum.fuelKg+=v.fuelKg;
    sum.waterKg+=v.waterKg;
    sum.oxygenKg+=v.oxygenKg;
    sum.sootKg+=v.sootKg;
    sum.releasedJ+=v.releasedJ;
    sum.dryingJ+=v.dryingJ;
    sum.airJ+=v.airJ;
    sum.radiantJ+=v.radiantJ;
    sum.materialJ+=v.materialJ;
    require(std::isfinite(sum.releasedJ+sum.waterKg+sum.oxygenKg+sum.fuelKg));
}
}

void CombustionAir::Deficits::reset() {
    cells.clear();
    index.reset();
}
double CombustionAir::Deficits::get(unsigned k) const {
    auto i=index.find(k);
    return i==index.count?0:cells[i].missing;
}
void CombustionAir::Deficits::add(unsigned k,double v) {
    if(!v) return;
    auto i=index.insert(k);
    if(i==cells.size()) {
        if(i>=262144) throw std::length_error("Oxygen record budget");
        cells.push_back({k,0});
    }
    cells[i].missing+=v;
    require(v>0 && cells[i].missing<=ambient);
}
CombustionAir::CombustionAir(int width,int height,Box world,Profile profile,bool timings,size_t regionTiles):
    CombustionAir(width,height,world,SharedAir::Resolution::fine,timings,
                  profile==Profile::experimental?Execution::equivalent:Execution::indexed,8,regionTiles,
                  profile==Profile::experimental?ThermalFlow::Solver::separable:ThermalFlow::Solver::conjugate,
                  Coverage::dense,profile==Profile::experimental?
                      TransportOptions{.retainInputs=true,.localShelter=true}:TransportOptions{}) {
    require(profile==Profile::reference || profile==Profile::experimental);
    preset=profile;
}
CombustionAir::CombustionAir(int width,int height,Box world,SharedAir::Resolution movement,bool timings,
                             Execution mode,unsigned period,size_t regionTiles,ThermalFlow::Solver solver,Coverage plans,TransportOptions tuning):
    field(width,height,world,{},policy(movement,timings,regionTiles,solver,tuning)),execution(mode),coverage(plans),options(tuning),cadence(period) {
    if(tuning.retainInputs || tuning.commonFractions || tuning.synchronousRenewal || tuning.localShelter)
        require((mode==Execution::predicted || mode==Execution::equivalent) && movement==SharedAir::Resolution::fine);
    require(plans==Coverage::dense || ((plans==Coverage::sparse || plans==Coverage::sparseEager) &&
            (mode==Execution::equivalent || mode==Execution::predicted) &&
            movement==SharedAir::Resolution::fine));
    require(period>=1 && period<=32);
    if(mode==Execution::soa) field.columns.emplace();
}
size_t CombustionAir::light(Vec pos,double kg,double rate,FuelCharge charge) {
    require(field.world.contains(pos));
    fires.push_back({charge,charge.burner(pos,kg,rate),{},0,rate});
    return fires.size()-1;
}
void CombustionAir::setCharge(size_t index,FuelCharge charge,double remainingAirJ,double rate) {
    auto &f=fires.at(index);
    auto burner=charge.burner(f.burner.position,0,rate);
    charge.use(remainingAirJ);
    burner.fuel=remainingAirJ;
    burner.on=f.burner.on && remainingAirJ>0;
    f={charge,burner,{},0,rate};
    quiet=false;
}
void CombustionAir::relocate(size_t index,Vec position) {
    require(field.world.contains(position));
    fires.at(index).burner.position=position;
}
CombustionAir::Census CombustionAir::census(Box focus,const Observer &observe) const {
    Census c;
    c.recordBytes=field.records()*sizeof(SharedAir::Entry)+current.cells.size()*sizeof(Deficits::Cell);
    for(auto &r:field.regions) c.outsideRegions+=!overlaps(r.box,focus);
    for(size_t i=0;i<field.records();++i) {
        auto [k,v]=field.observedEntry(i);
        Vec p{.5*k[0]+.25,.5*k[1]+.25,.5*k[2]+.25};
        double delta=std::abs(v.joules)/(AirField::capacity*cellVolume);
        if(observe) {
            if(v.joules) observe(p,Channel::heat,v.joules);
            if(v.smoke) observe(p,Channel::soot,v.smoke);
        }
        c.heat+=v.joules!=0;
        c.soot+=v.smoke!=0;
        c.hot+=delta>field.policy.threshold;
        c.peakK=std::max(c.peakK,delta);
        if(!focus.contains(p)) {++c.outsideGas;c.outsideJ+=v.joules;c.outsideG+=v.smoke;}
        if(!field.operatorAt(p)) {++c.unprojectedGas;c.unprojectedJ+=v.joules;}
    }
    auto inspect=[&](Deficits::Cell cell) {
        Vec p=centre(cell.key);
        if(observe) observe(p,Channel::oxygenDeficit,observed(cell));
        if(!focus.contains(p)) {++c.outsideOxygen;c.outsideDeficit+=observed(cell);}
        if(!field.operatorAt(p)) ++c.unprojectedOxygen;
    };
    if(grid) {
        c.recordBytes+=grid->blocks.size()*sizeof(OxygenGrid::Block)+grid->values.size()*sizeof(double);
        for(auto b:grid->blocks) for(unsigned i=0;i<8;++i) if(!b.mask || (b.mask&(1u<<i))) {
            auto k=OxygenGrid::child(b.key,i);
            inspect({k,grid->get(k)});
        }
    } else for(size_t i=0;i<current.cells.size();++i) inspect(current.cells[order.empty()?i:order[i]]);
    return c;
}
double CombustionAir::observed(Deficits::Cell cell) const {
    if(field.deferred) {
        auto [delta,n]=field.pendingAt(centre(cell.key));
        if(delta) return SharedAir::evaluate(cell.missing,delta->oxygen,n);
    }
    return cell.missing;
}
double CombustionAir::oxygen(Vec p) const {
    require(field.world.contains(p));
    return (ambient-observed({key(p),grid?grid->get(key(p)):current.get(key(p))}))/cellVolume;
}
double CombustionAir::deficit() const {
    double sum=0;
    if(grid) {
        if(!field.deferred) for(double v:grid->values) sum+=v;
        else for(auto b:grid->blocks) {
            if(!b.mask) sum+=grid->values[b.offset];
            else for(unsigned i=0;i<8;++i) if(b.mask&(1u<<i))
                sum+=observed({OxygenGrid::child(b.key,i),grid->values[OxygenGrid::rank(b,i)]});
        }
        return sum;
    }
    if(!field.deferred) {
        if(order.empty()) for(auto c:current.cells) sum+=c.missing;
        else for(unsigned i:order) sum+=current.cells[i].missing;
    } else if(routes.movement.matches(field.regions,current.cells.size())) {
        for(unsigned j=0;j<current.cells.size();++j) {
            unsigned i=order.empty()?j:order[j];
            auto [region,tile]=routes.movement.donors[i];
            double v=current.cells[i].missing;
            if(region>=0 && field.regions[region].pending) {
                auto &r=field.regions[region];
                v=SharedAir::evaluate(v,r.window->find(tile)->oxygen,r.pending);
            }
            sum+=v;
        }
    } else if(order.empty()) for(auto c:current.cells) sum+=observed(c);
    else for(unsigned i:order) sum+=observed(current.cells[i]);
    return sum;
}

struct CombustionAir::Step final: SharedAir::Exchange {
    CombustionAir &owner;
    double wind,dt;
    Work work;
    AirMaterials walls;
    std::shared_ptr<const AirPanels> boundaries;
    bool fixed{},partial{},retry{},spliced{};
    size_t additions{};
    using Clock=std::chrono::steady_clock;
    Clock::time_point now() const {return owner.field.policy.timings?Clock::now():Clock::time_point{};}
    double us(Clock::time_point t) const {
        return owner.field.policy.timings?std::chrono::duration<double,std::micro>(Clock::now()-t).count():0;
    }
    Step(CombustionAir &a,double speed,double seconds):owner(a),wind(speed),dt(seconds) {
        sparsePlans=a.coverage!=Coverage::dense;
        sparseEager=a.coverage==Coverage::sparseEager;
        localized=a.execution!=Execution::scan;
        localShelter=a.options.localShelter;
        retainInputs=a.options.retainInputs;
        commonFractions=a.options.commonFractions;
        share=commonFractions || a.execution==Execution::shared;
        equivalent=a.execution==Execution::equivalent;
        predict=equivalent || a.execution==Execution::predicted;
        defer=predict || a.execution==Execution::deferred;
        bool scheduled=defer || a.execution==Execution::distributedIncremental;
        incremental=scheduled || a.execution==Execution::incremental;
        distributed=scheduled || a.execution==Execution::distributedMovement || a.execution==Execution::distributedInterval;
        if(a.options.synchronousRenewal) distributed=false;
        integrated=scheduled || a.execution==Execution::interval || a.execution==Execution::distributedInterval;
        bool timed=integrated || distributed || a.execution==Execution::movement;
        if(timed && a.field.policy.movement==SharedAir::Resolution::fine) period=a.cadence;
        indexed=incremental || timed || share || a.execution==Execution::indexed;
        selective=indexed || a.execution==Execution::selective || a.execution==Execution::soa;
    }

    bool driven(Box box) const override {
        return std::any_of(owner.fires.begin(),owner.fires.end(),[&](auto &f) {
            return f.burner.on && f.burner.fuel>0 && box.contains(f.burner.position);
        });
    }
    double deficitAt(Vec p) const override {return owner.grid?owner.grid->get(key(p)):owner.current.get(key(p));}

    void settleOxygen(Vec p,double increment,unsigned age) override {
        if(owner.grid) return owner.grid->settle(key(p),increment,age);
        auto &c=owner.current;
        auto slot=c.index.find(key(p));
        require(slot<c.cells.size());
        auto &value=c.cells[slot].missing;
        value=SharedAir::evaluate(value,increment,age);
    }

    void scan(std::span<const SharedAir::Region> regions) {
        auto &out=owner.next;
        out.reset();
        work.oxygenStaged=work.oxygenDonors=owner.current.cells.size();
        for(auto cell:owner.current.cells) {
            Vec point=centre(cell.key);
            double spent=0;
            auto send=[&](int d,double velocity) {
                if(!velocity) return;
                double fraction=std::abs(velocity)*dt/.5;
                spent+=fraction;
                if(!(spent<=1)) throw AdvectionLimit{};
                Vec dest=point+axis[d]*(velocity>0?1:-1);
                double amount=cell.missing*fraction;
                if(owner.field.world.contains(dest)) out.add(key(dest),amount);
                else work.exportedDeficit+=amount;
            };
            auto region=std::find_if(regions.begin(),regions.end(),
                                     [&](auto &r){return r.box.contains(point);});
            if(region==regions.end()) send(0,wind);
            else {
                auto &tile=SharedAir::tile(*region,point);
                for(int d=0;d<3;++d) {
                    if(tile.low[d]<0) send(d,tile.low[d]);
                    if(tile.high[d]>0) send(d,tile.high[d]);
                }
            }
            out.add(cell.key,cell.missing*(1-spent));
        }
    }
    // On a new receiver or exact retirement rebuild in the same first-arrival
    // order as scan. The committed dictionary remains untouched on failure.
    void rebuild() {
        auto start=now();
        auto &r=owner.routes;
        owner.next.reset();
        for(unsigned i:r.arrivals) owner.next.add(owner.current.cells[i].key,r.amounts[i]);
        fixed=false;
        ++work.oxygenLayouts;
        work.layoutCopies+=r.arrivals.size();
        work.layoutUs+=us(start);
    }
    void receive(unsigned slot,double amount) {
        if(!amount) return;
        auto &r=owner.routes;
        if(!fixed) {
            owner.next.add(owner.current.cells[slot].key,amount);
            return;
        }
        if(partial && (r.movement.donors[slot].region<0 ||
                       r.movement.suspended(r.movement.donors[slot].region))) {
            retry=true;
            return;
        }
        double &total=r.amounts[slot];
        if(!total) r.arrivals.push_back(slot);
        total+=amount;
        require(amount>0 && total<=ambient);
    }
    void add(unsigned k,double amount) {
        if(!amount) return;
        if(owner.grid) {
            auto &g=*owner.grid;
            unsigned j=g.receiver(k);
            g.sums[j][OxygenGrid::lane(k)]+=amount;
            return;
        }
        if(fixed) {
            auto slot=owner.current.index.find(k);
            if(slot<owner.current.cells.size()) return receive(slot,amount);
            if(incremental) {
                // New receivers occupy a private suffix until coupled
                // publication. Multiple arrivals reduce in donor order.
                auto &fresh=owner.next;
                if(!additions) fresh.reset();
                fresh.add(k,amount);
                if(fresh.cells.size()>additions) {
                    owner.routes.arrivals.push_back(unsigned(owner.current.cells.size()+additions));
                    ++additions;
                }
                return;
            }
            if(partial) {retry=true;return;}
            rebuild();
        }
        owner.next.add(k,amount);
    }
    double missing(unsigned k) const {
        if(owner.grid) return owner.grid->staged(k);
        if(!fixed) return owner.next.get(k);
        auto slot=owner.current.index.find(k);
        if(slot==owner.current.cells.size()) return additions?owner.next.get(k):0;
        int region=owner.routes.movement.donors[slot].region;
        if(partial && (region<0 || owner.routes.movement.suspended(region)))
            return owner.current.cells[slot].missing;
        return owner.routes.amounts[slot];
    }
    bool bound{};
    void bind(std::span<const Box> boxes) {
        if(bound) return;
        bound=true;
        auto &r=owner.routes;
        auto &cells=owner.current.cells;
        auto find=[&](unsigned k) {
            auto i=owner.current.index.find(k);
            return i==cells.size()?-1:int(i);
        };
        auto start=now();
        work.oxygenBindings=r.movement.bind(boxes,cells.size(),incremental,[&](SharedAir::Key k) {
            return find(unsigned(k[0])|(unsigned(k[1])<<10)|(unsigned(k[2])<<20));
        },incremental,[&](unsigned i){return centre(cells[i].key);});
        work.routeTiles=r.movement.probes;
        work.retainedBoxes=r.movement.retained;
        if(work.oxygenBindings) r.runsValid=false;
        work.bindingUs=us(start);
    }
    std::span<const SharedAir::Routing::Input> oxygenInputs(std::span<const Box> boxes,size_t i) override {
        bind(boxes);
        return owner.routes.movement.inputs[i];
    }
    void route(std::span<const SharedAir::Region> regions,std::span<const Box> boxes) {
        bind(boxes);
        auto &r=owner.routes;
        auto &cells=owner.current.cells;
        auto find=[&](unsigned k) {
            auto i=owner.current.index.find(k);
            return i==cells.size()?-1:int(i);
        };
        if(defer && r.movement.filter(regions)) r.runsValid=false;
        auto start=now();
        if(r.adjacent.size()!=cells.size()) {
            auto first=incremental?r.adjacent.size():0;
            work.adjacentRows=cells.size()-first;
            r.adjacent.resize(cells.size());
            for(size_t i=first;i<cells.size();++i) {
                Vec p=centre(cells[i].key);
                for(int f=0;f<6;++f) {
                    Vec dest=p+axis[f/2]*(f%2?1:-1);
                    int slot=owner.field.world.contains(dest)?find(key(dest)):-2;
                    r.adjacent[i][f]=slot;
                    if(slot>=0 && size_t(slot)<first) r.adjacent[slot][f^1]=int(i);
                }
            }
        }
        work.adjacentUs=us(start);
        start=now();
        // First-arrival order can interleave active and quiet receivers.
        // A run can replace itself only if its end rank is unchanged.
        if(selective && !wind && !r.runsValid) {
            if(owner.order.empty()) {
                owner.order.resize(cells.size());
                for(unsigned j=0;j<cells.size();++j) owner.order[j]=j;
            }
            r.runs.clear();
            for(unsigned j=0;j<cells.size();++j) {
                int region=r.movement.donors[owner.order[j]].region;
                if(region<0 || r.movement.suspended(region)) continue;
                if(r.runs.empty() || r.runs.back().end!=j) r.runs.push_back({j,j});
                ++r.runs.back().end;
            }
            r.runsValid=true;
        }
        partial=selective && !wind && !cells.empty() && !r.complete(cells.size());
        // A source in an unbound slot can create a new receiver after
        // transport. Use the complete candidate from the start in this case.
        if(partial) for(auto &f:owner.fires) if(f.burner.on && f.burner.fuel>0) {
            int i=find(key(f.burner.position));
            if(i<0 || r.movement.donors[i].region<0) {partial=false;break;}
        }
        work.runsUs=us(start);
        start=now();
        fixed=true;
        r.arrivals.clear();
        auto donor=[&](unsigned i) {
            auto [region,tile]=r.movement.donors[i];
            auto cell=cells[i];
            if((region<0 && !wind) || r.movement.suspended(region)) {
                receive(i,cell.missing);
                return;
            }
            ++work.oxygenDonors;
            if(integrated && region>=0 && regions[region].planned()) {
                receive(i,cell.missing+regions[region].window->find(tile)->oxygen);
                return;
            }
            double spent=0;
            auto apply=[&](int f,double fraction) {
                spent+=fraction;
                if(!(spent<=1)) throw AdvectionLimit{};
                double amount=cell.missing*fraction;
                int slot=r.adjacent[i][f];
                if(slot>=0) receive(unsigned(slot),amount);
                else if(slot==-2) work.exportedDeficit+=amount;
                else add(key(centre(cell.key)+axis[f/2]*(f%2?1:-1)),amount);
            };
            auto send=[&](int f,double speed) {
                if(speed>0) apply(f,speed*dt/.5);
            };
            if(region<0) send(wind>0,std::abs(wind));
            else if(stream && stream->replay(region,tile,[&](int f,double fraction) {
                ++work.sharedFaces;
                apply(f,fraction);
            })) ++work.sharedDonors;
            else {
                auto &face=regions[region].faces()[tile];
                for(int d=0;d<3;++d) {
                    send(2*d,-face.low[d]);
                    send(2*d+1,face.high[d]);
                }
            }
            receive(i,cell.missing*(1-spent));
        };
        if(partial) {
            r.amounts.resize(cells.size());
            for(auto run:r.runs) {
                work.oxygenStaged+=run.end-run.first;
                for(unsigned j=run.first;j<run.end;++j) r.amounts[owner.order[j]]=0;
            }
            size_t expected=0;
            if(incremental) r.cuts.clear();
            for(auto run:r.runs) {
                expected+=run.end-run.first;
                for(unsigned j=run.first;j<run.end;++j) donor(owner.order[j]);
                if(retry) break;
                if(incremental) {
                    r.cuts.push_back(unsigned(r.arrivals.size()));
                    spliced|=r.arrivals.size()!=expected;
                } else if(r.arrivals.size()!=expected) {retry=true;break;}
            }
            if(!retry) return;
            // Replay from committed quantities, including the exact placement
            // of quiet arrivals between runs. No fuel or film work yet.
            ++work.oxygenRetries;
            work.discarded=work.oxygenDonors;
            work.discardUs=us(start);
            additions=0;
            spliced=false;
            partial=false;
            work.exportedDeficit=0;
            work.oxygenDonors=work.sharedDonors=work.sharedFaces=0;
            r.arrivals.clear();
        }
        work.oxygenStaged+=cells.size();
        r.amounts.assign(cells.size(),0);
        for(unsigned j=0;j<cells.size();++j) donor(owner.order.empty()?j:owner.order[j]);
    }
    // Quiet runs only retain themselves in calm air. If an active run
    // changes length, merge its first arrivals with the old quiet ranks.
    // No donor is advanced twice. Rebuild only for actual retirements.
    void prepareOrder() {
        auto &r=owner.routes;
        auto &old=owner.current;
        spliced|=partial && additions;
        if(spliced) {
            r.merged.clear();
            unsigned rank=0,prior=0;
            for(size_t i=0;i<r.runs.size();++i) {
                auto run=r.runs[i];
                r.merged.insert(r.merged.end(),owner.order.begin()+rank,owner.order.begin()+run.first);
                r.merged.insert(r.merged.end(),r.arrivals.begin()+prior,r.arrivals.begin()+r.cuts[i]);
                rank=run.end;
                prior=r.cuts[i];
            }
            r.merged.insert(r.merged.end(),owner.order.begin()+rank,owner.order.end());
            // A source can restore an exactly depleted active cell last.
            r.merged.insert(r.merged.end(),r.arrivals.begin()+prior,r.arrivals.end());
            work.orderCopies=r.merged.size();
        }
        if(partial && !spliced) return;
        auto &sequence=spliced?r.merged:r.arrivals;
        size_t n=old.cells.size()+additions;
        if(sequence.size()!=n) {
            Deficits replacement;
            for(auto i:sequence) {
                if(i>=old.cells.size()) {
                    auto v=owner.next.cells[i-old.cells.size()];
                    replacement.add(v.key,v.missing);
                } else {
                    auto v=old.cells[i];
                    int region=r.movement.donors[i].region;
                    bool quiet=partial && (region<0 || r.movement.suspended(region));
                    replacement.add(v.key,quiet?v.missing:r.amounts[i]);
                }
            }
            owner.next=std::move(replacement);
            partial=fixed=false;
            work.layoutCopies+=sequence.size();
            ++work.oxygenLayouts;
        } else if(additions) {
            if(n>262144) throw std::length_error("Oxygen record budget");
            if(n>old.cells.capacity()) old.cells.reserve(std::bit_ceil(n));
            old.index.reserve(n);
            work.appended=additions;
        }
    }
    std::span<const SharedAir::Deposit> stage(std::span<const SharedAir::Region> regions,std::span<const Box> boxes,
                                              const std::function<double(Vec)> &readJ) override {
        using Clock=std::chrono::steady_clock;
        bool profile=owner.field.policy.timings;
        auto start=profile?Clock::now():Clock::time_point{};
        if(owner.grid) owner.grid->transport(regions,owner.field.world,wind,dt,work);
        else if(localized) route(regions,boxes);
        else scan(regions);
        // Charge each crossing once even when route retried a sparse write.
        if(integrated) for(auto &r:regions) if(r.planned()) {
            work.exportedDeficit+=r.window->exported.oxygen;
            if(r.elapsed==1) for(auto &row:r.window->rows) if(row.seedOxygen)
                add(key(r.centre(row.tile)),row.change.oxygen);
        }
        if(profile) work.oxygenUs=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        owner.pending=owner.fires;
        owner.deposits.clear();
        if(walls.layout) walls.exchangeFixed(readJ,[&](Vec p,double joules) {
            owner.deposits.push_back({p,{0,joules}});
        },dt,profile?&work.films:nullptr);
        filmDeposits=owner.deposits.size();
        // Plan from starting concentrations and finite stocks. Allocate the
        // post-transport oxygen once per cell, proportionally to actual demand.
        auto combustion=now();
        auto &groups=owner.groups;
        groups.reset();
        owner.requests.clear();
        owner.demand.clear();
        for(auto &f:owner.pending) {
            auto &b=f.burner;
            auto burn=planBurn(b.model,owner.oxygen(b.position),b.on,b.fuel,dt);
            auto group=groups.insert(key(b.position));
            if(group==owner.demand.size()) owner.demand.push_back(0);
            owner.demand[group]+=burn.rate.oxygenRate;
            owner.requests.push_back({burn,group});
        }
        for(auto slot:groups.slots) if(slot.tag) {
            auto &rate=owner.demand[slot.ordinal];
            require(std::isfinite(rate));
            double limit=.95*(ambient-missing(slot.tag-1))/dt;
            if(rate>limit) {
                ++work.sharedLimits;
                rate=limit/rate;
            } else rate=1;
        }
        for(size_t i=0;i<owner.pending.size();++i) {
            auto &f=owner.pending[i];
            auto &b=f.burner;
            unsigned k=key(b.position);
            auto [burn,group]=owner.requests[i];
            double scale=owner.demand[group];
            if(scale<1) burn=planBurn(b.model,owner.oxygen(b.position),b.on,b.fuel,dt,
                                     scale*burn.rate.oxygenRate);
            f.intensity=burn.rate.intensity;
            f.last=f.charge.use(dt*burn.rate.watts);
            // Refuse stocks too large to record the debit at this rate.
            require(!f.last.airJ || burn.remainingJ<b.fuel);
            b.fuel=burn.remainingJ;
            accumulate(work.used,f.last);
            add(k,f.last.oxygenKg/FuelCharge::oxygenKgPerM3);
            if(f.last.airJ) owner.deposits.push_back({b.position,{1000*f.last.sootKg,f.last.airJ}});
        }
        work.oxygenBurnUs=us(combustion);
        if(owner.grid) {
            auto pack=now();
            double w=owner.field.width;
            owner.grid->prepare(owner.pending,regions,boundaries,{w,double(owner.field.height),w},work);
            work.oxygenPackUs=us(pack);
        } else if(incremental) {
            auto layout=now();
            prepareOrder();
            work.layoutUs+=us(layout);
        } else if(fixed && !partial && owner.routes.arrivals.size()!=owner.current.cells.size()) rebuild();
        return owner.deposits;
    }
};

CombustionAir::Work CombustionAir::advance(double wind,std::shared_ptr<const AirPanels> panels,
                                           AirMaterials *materials,AirMixing mixing) {
    require(frequency==20 && accepted%3000==0);
    return evolve(3000,wind,std::move(panels),materials,mixing);
}

void CombustionAir::configureMovement(unsigned maxMs,double toleranceK) {
    require(!elapsed && preset==Profile::experimental && (!maxMs || (maxMs>=100 && maxMs<=500)));
    require(std::isfinite(toleranceK) && toleranceK>=0 && (maxMs || !toleranceK));
    refreshMs=maxMs;
    driftK=toleranceK;
}

void CombustionAir::configureRate(unsigned hz) {
    require(!elapsed && preset==Profile::experimental && (hz==10 || hz==12 || hz==20));
    frequency=hz;
}
uint64_t CombustionAir::nextAppointment() const {
    auto interval=unitsPerSecond/frequency;
    auto remaining=interval-accepted%interval;
    require(remaining<=std::numeric_limits<uint64_t>::max()-accepted);
    return accepted+remaining;
}

CombustionAir::Interval CombustionAir::advanceTo(uint64_t end,double wind,std::shared_ptr<const AirPanels> panels,
                                                AirMaterials *materials,AirMixing mixing) {
    require(preset==Profile::experimental && end>accepted && end<=nextAppointment());
    uint64_t length=end-accepted;
    Interval result;
    if(!mixing.valid(double(length)/unitsPerSecond)) {
        require(length>3000 && mixing.valid(double((length+1)/2)/unitsPerSecond));
        result.cause=Split::diffusion;
    } else try {
        result.first=evolve(length,wind,panels,materials,mixing);
        return result;
    } catch(const AdvectionLimit &) {
        if(length<=3000) throw;
        result.cause=Split::advection;
    } catch(const ConductionLimit &) {
        if(length<=3000) throw;
        result.cause=Split::conduction;
    }
    // Only split proposals need a branch. Publish neither half if the
    // second one fails. Keep both receipts for full interval accounting.
    auto branch=*this;
    AirMaterials walls;
    if(materials) walls=*materials;
    auto half=[&](uint64_t n) {return branch.evolve(n,wind,panels,materials?&walls:nullptr,mixing);};
    result.first=half(length/2);
    auto receipt=walls.last();
    result.second=std::make_unique<Work>(half(length-length/2));
    static_assert(std::is_nothrow_move_assignable_v<CombustionAir>);
    *this=std::move(branch);
    if(materials) {
        walls.receipt.toAir+=receipt.toAir;
        walls.receipt.fromAir+=receipt.fromAir;
        *materials=std::move(walls);
    }
    return result;
}

CombustionAir::Work CombustionAir::evolve(uint64_t length,double wind,std::shared_ptr<const AirPanels> panels,
                                          AirMaterials *materials,AirMixing mixing) {
    require(length>0 && length<=std::numeric_limits<uint64_t>::max()-accepted);
    double dt=double(length)/unitsPerSecond;
    // A completed quiescent step certifies the last receipts, geometry,
    // movement and retained state. All external wake inputs are checked.
    require(elapsed<std::numeric_limits<uint64_t>::max());
    require(mixing.valid(dt));
    bool still=execution!=Execution::scan && wind==0 && !panels && !materials &&
        std::none_of(fires.begin(),fires.end(),[](auto &f){return f.burner.on && f.burner.fuel>0;});
    if(still && quiet && quietLaw==mixing) {
        Work w;
        w.idle=true;
        ++elapsed;
        accepted+=length;
        return w;
    }
    Step step(*this,wind,dt);
    if(refreshMs) {
        step.start=accepted;
        step.end=accepted+length;
        step.maxAge=refreshMs*(unitsPerSecond/1000);
        step.driftK=driftK;
        for(auto &f:fires) if(f.burner.on && f.burner.fuel>0)
            step.sources.push_back({f.burner.position,f.burner.model.watts,f.intensity});
    }
    // A clipped interval cannot reuse or start a uniform-duration plan.
    // The named profile keeps at most 400 ms of certified increments.
    if(length!=unitsPerSecond/frequency) step.period=1;
    else if(frequency!=20) step.period=std::min(step.period,unsigned(24000/length));
    // Transport windows predict advection alone. Settle pending slices
    // before a mixing step and allow plans again when mixing is disabled.
    if(mixing.enabled()) step.period=1;
    if(materials) {
        require(materials->geometry==panels);
        // Each installed film receiver is one of the two adjacent
        // samples of a panel tile. Its entire pressure support stays eager.
        if(!step.localShelter) step.period=1;
        step.walls=*materials;
        step.walls.receipt={};
    }
    if(grid) step.boundaries=panels;
    step.work.air=field.advanceWith(dt,wind,std::move(panels),{},&step,mixing);
    // All fallible work precedes publication of the coupled result.
    static_assert(std::is_nothrow_move_assignable_v<AirMaterials>);
    if(materials) *materials=std::move(step.walls);
    fires.swap(pending);
    accepted+=length;
    // A still field with no pressure support and no actual mixing
    // transfer is a fixed point for this exact law, including its bands.
    quiet=still && !step.work.air.regions && !step.work.air.mixTiles;
    quietLaw=mixing;
    auto publish=step.now();
    auto oldSize=current.cells.size();
    if(grid) grid->publish();
    else if(step.work.appended) {
        for(auto cell:next.cells) {
            current.index.appendReserved(cell.key);
            current.cells.push_back(cell);
        }
        routes.runsValid=false;
    }
    if(grid) {
        step.work.oxygenPublishUs=step.us(publish);
        ++elapsed;
        return step.work;
    }
    if(step.partial && step.spliced) {
        for(unsigned i:routes.arrivals) if(i<oldSize) current.cells[i].missing=routes.amounts[i];
        order.swap(routes.merged);
        routes.runsValid=false;
        step.work.oxygenPublished=routes.arrivals.size();
    } else if(step.partial) {
        size_t pos=0;
        for(auto run:routes.runs) for(unsigned j=run.first;j<run.end;++j) {
            auto i=routes.arrivals[pos++];
            current.cells[i].missing=routes.amounts[i];
            order[j]=i;
        }
        step.work.oxygenPublished=pos;
    } else if(step.fixed) {
        // A complete run survives any permutation of the same addresses.
        if(wind || !routes.complete(current.cells.size())) routes.runsValid=false;
        step.work.oxygenPublished=current.cells.size();
        order.swap(routes.arrivals);
        for(size_t i=0;i<oldSize;++i) current.cells[i].missing=routes.amounts[i];
    } else {
        std::swap(current,next);
        step.work.oxygenPublished=current.cells.size();
        routes.runsValid=false;
        order.clear();
        routes.movement.valid=false;
        routes.adjacent.clear();
        if(routes.amounts.capacity()>std::max<size_t>(32,4*current.cells.size())) {
            routes={};
            order={};
        }
    }
    if(next.cells.capacity()>std::max<size_t>(32,4*current.cells.size())) next={};
    step.work.oxygenPublishUs=step.us(publish);
    ++elapsed;
    return step.work;
}
} // namespace spatial
