#include "basin_spill.hpp"

namespace spatial {
namespace {
using records::valid;
constexpr double density = SettledBasin::density;
}

Liquid BasinSpill::Settled::projected(double floor) const {
    auto total=basin.inventory();
    double kg=std::max(0.,basin.level()-floor)*(density*pitch*pitch);
    return {kg,total.kg ? kg*(total.joules/total.kg) : 0.};
}
size_t BasinSpill::Settled::storageBytes() const {
    return sizeof(*this)+basin.storageBytes()-sizeof(basin)+runs.capacity()*sizeof(Run);
}
size_t BasinSpill::storageBytes() const {
    return std::visit([](auto &s){return sizeof(BasinSpill)-sizeof(s)+s.storageBytes();},owner);
}

BasinSpill::Report BasinSpill::settle() {
    if (compact())
        return {Result::unchanged,unsigned(std::get<Settled>(owner).runs.size())};
    auto &f=std::get<SpillField>(owner);
    if (!f.resting()) return {Result::active};
    // Merge equal rows into strips, then equal floors within each strip.
    // Reject walls, split lower pools and excessive W1 validation work.
    std::vector<Box> interior;
    for (unsigned z=0; z<f.nz;) {
        unsigned back=z+1;
        while (back<f.nz && std::equal(f.cells.begin()+z*f.nx,f.cells.begin()+(z+1)*f.nx,
                  f.cells.begin()+back*f.nx,[](auto &a,auto &b){return a.floor==b.floor;}))
            ++back;
        for (unsigned x=0; x<f.nx;) {
            unsigned end=x+1;
            double y=f.tile(z*f.nx+x).floor;
            while (end<f.nx && f.tile(z*f.nx+end).floor==y) ++end;
            if (interior.size()>=1024) return {Result::shape};
            interior.push_back({{x*f.dx,y,z*f.dx},{end*f.dx,f.top,back*f.dx}});
            x=end;
        }
        z=back;
    }
    Liquid total{};
    for (unsigned i=0; i<f.cells.size(); ++i) {
        auto &p=f.tile(i);
        if (p.walls) return {Result::wall};
        auto old=total;
        total.add(p.water);
        if ((old.kg && p.water.kg && total.kg<=std::max(old.kg,p.water.kg)) ||
            (old.joules && p.water.joules && total.joules<=std::max(old.joules,p.water.joules)))
            return {Result::precision};
    }
    std::optional<SettledBasin> basin;
    try {
        basin.emplace(std::move(interior),SpillField::gravity);
    } catch (const std::invalid_argument &) {
        return {Result::shape};
    }
    auto transfer=total;
    basin->pour(transfer);
    if (transfer.kg || transfer.joules) return {Result::precision};
    Settled next{std::move(*basin),f.nx,f.nz,f.dx,f.top,f.supply,f.collected,f.clock,{}};
    Report report{Result::accepted};
    for (unsigned i=0; i<f.cells.size(); ++i) {
        auto &p=f.tile(i);
        auto projected=next.projected(p.floor);
        auto water=p.water;
        double dm=water.kg-projected.kg, dJ=water.joules-projected.joules;
        report.absoluteKg+=std::abs(dm);
        report.maxDepthError=std::max(report.maxDepthError,std::abs(dm)/(density*f.dx*f.dx));
        if (bool(water.kg)!=bool(projected.kg)) return {Result::boundary};
        if (water.kg && std::abs(water.joules/water.kg-total.joules/total.kg)>WaterPool::specificHeat*1e-6)
            return {Result::temperature};
        auto exact=[](double a,double b){return std::bit_cast<records::U64>(a)==std::bit_cast<records::U64>(b);};
        if (!exact(projected.kg+dm,water.kg) || !exact(projected.joules+dJ,water.joules))
            return {Result::precision};
        auto &runs=next.runs;
        if (!runs.empty() && runs.back().floor==p.floor &&
            runs.back().deltaKg==dm && runs.back().deltaJ==dJ)
            runs.back().end=i+1;
        else
            runs.push_back({i+1,p.floor,dm,dJ});
    }
    report.runs=unsigned(next.runs.size());
    if (report.maxDepthError>SpillField::tolerance) report.result=Result::head;
    else if (next.storageBytes()-sizeof(next)>=f.storageBytes()-sizeof(f)) report.result=Result::storage;
    else owner=std::move(next);
    return report;
}

SpillTile BasinSpill::tile(unsigned i) const {
    if (auto f=std::get_if<SpillField>(&owner)) return f->tile(i);
    auto &s=std::get<Settled>(owner);
    valid(i<s.width*s.depth);
    auto &r=*std::upper_bound(s.runs.begin(),s.runs.end(),i,
        [](unsigned index, const Run &run){return index<run.end;});
    auto projected=s.projected(r.floor);
    return {r.floor,{projected.kg+r.deltaKg,projected.joules+r.deltaJ}};
}

SpillField BasinSpill::expand(const Settled &s) {
    std::vector<double> floors;
    floors.reserve(s.width*s.depth);
    for (auto &r : s.runs) floors.resize(r.end,r.floor);
    SpillField next(s.width,s.depth,s.pitch,s.rim,floors,s.tank);
    next.clock=s.tick;
    next.collected=s.collected;
    unsigned i=0;
    for (auto &r : s.runs) {
        auto p=s.projected(r.floor);
        while (i<r.end) next.cells[i++].water={p.kg+r.deltaKg,p.joules+r.deltaJ};
    }
    return next;
}
SpillField &BasinSpill::activate() {
    if (auto s=std::get_if<Settled>(&owner)) owner=expand(*s);
    return std::get<SpillField>(owner);
}
void BasinSpill::feed(SettledBasin &donor,double kg) {
    auto tank=compact()?std::get<Settled>(owner).tank:std::get<SpillField>(owner).tank();
    valid(!tank.water.kg && tank.opening>0 && kg>=1e-100 &&
          kg<=1e9 && kg<=1e6*tank.area);
    auto next=donor;
    next.drain(kg,tank.water);
    tank.open=true;
    activate().supply=tank;
    donor=std::move(next);
}
SpillStep BasinSpill::advance() {
    if (auto f=std::get_if<SpillField>(&owner)) return f->advance();
    auto &s=std::get<Settled>(owner);
    valid(s.tick!=std::numeric_limits<records::U64>::max());
    ++s.tick;
    return {};
}
save::Bytes BasinSpill::checkpoint() const {
    if (auto s=std::get_if<Settled>(&owner)) return expand(*s).checkpoint();
    return std::get<SpillField>(owner).checkpoint();
}
} // namespace spatial
