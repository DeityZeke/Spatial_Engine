#include "thermal.hpp"
#include "surfaces.hpp"
#include "support_validation.hpp"
#include <chrono>

namespace spatial {
namespace {
using Clock = std::chrono::steady_clock;
using Cells = std::vector<HeatRegion>;
void require(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid thermal state or forcing");
}
bool valid(Box b) {
    return volume(b) > 0 && std::isfinite(volume(b) + length(b.lo) + length(b.hi));
}
void include(std::optional<Box> &result, Box b) {
    if (!result) {
        result = b;
        return;
    }
    auto &[lo, hi] = *result;
    lo = {std::min(lo.x, b.lo.x), std::min(lo.y, b.lo.y), std::min(lo.z, b.lo.z)};
    hi = {std::max(hi.x, b.hi.x), std::max(hi.y, b.hi.y), std::max(hi.z, b.hi.z)};
}
struct Timer {
    ThermalWork *out;
    Clock::time_point last;
    explicit Timer(ThermalWork *work) : out(work), last(work ? Clock::now() : Clock::time_point{}) {}
    void mark(double ThermalWork::*metric) {
        if (!out)
            return;
        auto now = Clock::now();
        out->*metric += std::chrono::duration<double, std::milli>(now - last).count();
        last = now;
    }
    void scratch(size_t bytes) {
        if (out)
            out->scratchBytes = std::max(out->scratchBytes, bytes);
    }
};
void subdivide(Cells &cells, Box focus, double spacing, std::optional<Box> &changed) {
    refineRegions(cells, focus, spacing, ThermalBody::limit, [&](Heat parent, Box a, Box b) {
        include(changed, a);
        include(changed, b);
        double ratio = volume(a) / (volume(a) + volume(b));
        Heat left{parent.material, parent.capacity * ratio, parent.joules * ratio};
        Heat right{parent.material, parent.capacity - left.capacity, parent.joules - left.joules};
        require(left.capacity > 0 && right.capacity > 0);
        return std::pair{left, right};
    });
}
} // namespace
// Shared face area times reciprocal series resistance per unit area.
// Every coarse/fine patch participates once, with opposite signs.
double faceConductance(Box a, Box b, double k1, double k2, double resistance) {
    require(std::isfinite(resistance) && resistance >= 0);
    if (k1 == 0 || k2 == 0)
        return 0;
    auto patch = faceContact(a, b);
    if (!patch)
        return 0;
    auto axis = patch->axis;
    return patch->area() / (resistance + .5 * ((a.hi[axis] - a.lo[axis]) / k1 + (b.hi[axis] - b.lo[axis]) / k2));
}
double phaseFraction(double surplusJ, double latentJ) {
    require(latentJ > 0 && std::isfinite(latentJ) && std::isfinite(surplusJ));
    return std::clamp(surplusJ / latentJ, 0., 1.);
}
ThermalState ThermalBody::state(const Heat &h) const {
    auto &m = materials->at(h.material);
    auto [melt, latent] = m.phase;
    if (!latent)
        return {reference + h.joules / h.capacity, 0};
    // Reference and initial temperatures exactly at the transition denote solid.
    double width = h.capacity * (latent / m.specificHeat);
    double start = h.capacity * (melt - reference) - (reference > melt ? width : 0.);
    double progress = h.joules - start;
    require(width > 0 && std::isfinite(width) && std::isfinite(progress));
    if (progress < 0)
        return {melt + progress / h.capacity, 0};
    if (progress > width)
        return {melt + (progress - width) / h.capacity, 1};
    return {melt, phaseFraction(progress, width)};
}
Heat ThermalBody::initialHeat(const ThermalMaterial &m, size_t i, double reference) {
    require(valid(m.support) && m.density > 0 && m.specificHeat > 0 && m.conductivity >= 0 &&
            m.initial >= -273.15 && std::isfinite(m.conductivity + std::abs(m.initial)));
    double c = m.density * m.specificHeat * volume(m.support);
    double energy = c * (m.initial - reference);
    auto [melt, latent] = m.phase;
    require(latent >= 0 && std::isfinite(latent) && std::isfinite(melt) && melt >= -273.15);
    if (latent) {
        double width = c * (latent / m.specificHeat);
        require(width > 0 && std::isfinite(width + std::abs(c * (melt - reference))));
        energy += width * (int(m.initial > melt) - int(reference > melt));
    }
    require(c > 0 && std::isfinite(c + std::abs(energy)));
    return {i, c, energy};
}
ThermalBody::ThermalBody(DomainId domain, std::shared_ptr<const Domains> space,
                         std::vector<ThermalMaterial> blocks, double referenceC)
    : id(domain), reference(referenceC), frames(std::move(space)) {
    require(frames && id && !blocks.empty() && blocks.size() <= limit && std::isfinite(reference) &&
            reference >= -273.15);
    auto index = frames->get(id).geometry;
    require(index && index->complete() && index->bounds().has_value());
    Cells initial;
    initial.reserve(blocks.size());
    std::optional<Box> bounds;
    for (size_t i = 0; i < blocks.size(); i++) {
        auto &m = blocks[i];
        require(intersection(m.support, *index->bounds()) == m.support);
        auto heat = initialHeat(m, i, reference);
        initial.push_back({m.support, heat});
        ledger.initial += heat.joules;
        include(bounds, m.support);
    }
    require(std::isfinite(ledger.initial) && detail::disjoint(blocks, &ThermalMaterial::support));
    ledger.stored = ledger.initial;
    extent = *bounds;
    materials = std::make_shared<const std::vector<ThermalMaterial>>(std::move(blocks));
    cells = std::make_shared<const Cells>(std::move(initial));
}
size_t ThermalBody::storageBytes() const {
    size_t bytes = sizeof(*this) + sizeof(*cells) + cells->capacity() * sizeof(HeatRegion) +
                   sizeof(*materials) + materials->capacity() * sizeof(ThermalMaterial);
    for (auto &entry : log.records())
        bytes += sizeof(entry) + entry.changes.capacity() * sizeof(Change);
    return bytes;
}
void ThermalBody::place(std::shared_ptr<const Domains> next) {
    require(next && next->revision() > frames->revision() &&
            next->get(id).geometry == frames->get(id).geometry);
    auto staged = log.stage(log.revision(), 1,
                            {{id, Channel::pose, Support(extent, pose()), Support(extent, next->world(id))}});
    frames = std::move(next);
    log = std::move(staged);
}
void ThermalBody::publish(Cells &&next, HeatBudget balance, bool physical, bool representation, Box changed) {
    balance.stored = 0;
    for (auto &c : next) {
        require(c.value.capacity > 0 && std::isfinite(degrees(c.value)) && degrees(c.value) >= -273.15);
        balance.stored += c.value.joules;
    }
    require(balance.balanced());
    Support scope(changed, pose());
    std::vector<Change> delta;
    if (physical)
        delta.push_back({id, Channel::temperature, scope, scope});
    if (representation)
        delta.push_back({id, Channel::representation, scope, scope});
    auto staged = log.stage(log.revision(), 2, std::move(delta));
    auto data = std::make_shared<const Cells>(std::move(next));
    cells = std::move(data);
    log = std::move(staged);
    fieldRevision = log.revision();
    ledger = balance;
}
void ThermalBody::refine(Box focus, double spacing, ThermalWork *work) {
    Timer timer(work);
    Cells next = *cells;
    std::optional<Box> changed;
    subdivide(next, focus, spacing, changed);
    timer.scratch(next.capacity() * sizeof(HeatRegion));
    timer.mark(&ThermalWork::refineMs);
    if (changed)
        publish(std::move(next), ledger, false, true, *changed);
    timer.mark(&ThermalWork::publishMs);
}
void ThermalBody::layers(int axis,double depth) {
    require(axis>=0 && axis<3 && depth>0 && std::isfinite(depth));
    Cells next;
    auto set=[&](Vec &p,double x) { (axis==0?p.x:axis==1?p.y:p.z)=x; };
    for(auto cell:*cells) {
        auto &b=cell.support;
        if(b.hi[axis]-b.lo[axis]>2*depth) {
            for(double plane:{b.lo[axis]+depth,b.hi[axis]-depth}) {
                require(plane>b.lo[axis] && plane<b.hi[axis]);
                HeatRegion slice=cell;
                set(slice.support.hi,plane);
                double share=volume(slice.support)/volume(b);
                slice.value.capacity*=share;
                slice.value.joules*=share;
                cell.value.capacity-=slice.value.capacity;
                cell.value.joules-=slice.value.joules;
                set(b.lo,plane);
                next.push_back(slice);
            }
        }
        next.push_back(cell);
        require(next.size()<=limit);
    }
    if(next.size()!=cells->size()) publish(std::move(next),ledger,false,true,extent);
}
ThermalStencil::ThermalStencil(const ThermalBody &b) {
    std::vector<Box> neighbours;
    for(auto &r:*b.cells)
        layout.push_back({r.support,b.materials->at(r.value.material).conductivity});
    for(size_t i=0;i<layout.size();++i) {
        auto &a=layout[i];
        neighbours.clear();
        for(size_t j=0;j<layout.size();++j) if(i!=j) {
            auto &other=layout[j];
            neighbours.push_back(other.box);
            if(j<i) {
                double g=faceConductance(a.box,other.box,a.conductivity,other.conductivity);
                if(g>0) links.push_back({i,j,g});
            }
        }
        auto skin=surfaceExposure(a.box,neighbours);
        for(auto &p:skin.patches) exposed.push_back({i,p});
    }
}
bool ThermalStencil::matches(const ThermalBody &b) const {
    if(layout.size()!=b.cells->size()) return false;
    for(size_t i=0;i<layout.size();++i) {
        auto &r=(*b.cells)[i];
        if(r.support!=layout[i].box || b.materials->at(r.value.material).conductivity!=layout[i].conductivity)
            return false;
    }
    return true;
}
void ThermalBody::advance(Heating h, ThermalWork *work) {
    step(h,work,nullptr,{});
}
std::vector<double> ThermalBody::step(Heating h,ThermalWork *work,const ThermalStencil *stencil,
                                      std::span<const Film> films) {
    require(!stencil || (stencil->matches(*this) && !h.spacing));
    require(h.seconds > 0 && h.watts >= 0 && h.exchange >= 0 && h.spacing >= 0 && h.bath >= -273.15 &&
            std::isfinite(h.seconds + h.watts + h.exchange + h.spacing + std::abs(h.bath)) &&
            (!h.watts || valid(h.source)));
    Timer timer(work);
    auto balance = ledger;
    Cells next = *cells;
    std::optional<Box> changed;
    if (h.watts && h.spacing) {
        // Leave one fine cell of receiving material around the source.
        Vec halo{h.spacing, h.spacing, h.spacing};
        subdivide(next, {h.source.lo - halo, h.source.hi + halo}, h.spacing, changed);
    }
    bool representation = changed.has_value();
    timer.mark(&ThermalWork::refineMs);
    struct Flux {
        double energy{}, conductance{};
    };
    std::vector<Flux> flux(next.size());
    timer.scratch(next.capacity() * sizeof(HeatRegion) + flux.capacity() * sizeof(Flux));
    if (h.watts) {
        double occupied = 0;
        for (auto &r : next)
            occupied += volume(intersection(r.support, h.source));
        require(occupied > 0);
        double input = h.watts * h.seconds;
        balance.supplied += input;
        for (size_t i = 0; i < next.size(); i++)
            flux[i].energy = input * (volume(intersection(next[i].support, h.source)) / occupied);
    }
    timer.mark(&ThermalWork::sourceMs);
    std::vector<double> exported;
    exported.reserve(films.size());
    for(auto &f:films) {
        require(f.region<next.size() && f.conductance>=0 && f.degrees>=-273.15 &&
                std::isfinite(f.conductance+std::abs(f.degrees)));
        double q=h.seconds*f.conductance*(degrees(next[f.region].value)-f.degrees);
        require(std::isfinite(q));
        exported.push_back(q);
        flux[f.region].energy-=q;
        flux[f.region].conductance+=f.conductance;
        balance.exported+=q;
    }
    auto conduct=[&](size_t i,size_t j,double g) {
        double q=h.seconds*g*(degrees(next[j].value)-degrees(next[i].value));
        flux[i].energy+=q;
        flux[j].energy-=q;
        flux[i].conductance+=g;
        flux[j].conductance+=g;
    };
    if(stencil) {
        for(auto &link:stencil->links) conduct(link.i,link.j,link.conductance);
    } else for (size_t i = 0; i < next.size(); i++) {
        auto &a = next[i];
        double t = degrees(a.value);
        double loss = h.seconds * h.exchange * a.value.capacity * (t - h.bath);
        flux[i].energy -= loss;
        balance.exported += loss;
        for (size_t j = 0; j < i; j++) {
            auto &b = next[j];
            double g = faceConductance(a.support, b.support, (*materials)[a.value.material].conductivity,
                                       (*materials)[b.value.material].conductivity);
            if (g != 0) conduct(i,j,g);
        }
    }
    bool physical = false;
    for (size_t i = 0; i < next.size(); i++) {
        auto &r = next[i];
        if(!(h.seconds * (h.exchange + flux[i].conductance / r.value.capacity) <= 1)) throw ConductionLimit{};
        bool active = std::abs(flux[i].energy) > r.value.capacity * 1e-7;
        if (flux[i].energy != 0 || active != r.active)
            include(changed, r.support);
        physical |= flux[i].energy != 0;
        if (active != r.active && flux[i].energy == 0)
            representation = true;
        r.active = active;
        r.value.joules += flux[i].energy;
    }
    timer.mark(&ThermalWork::transportMs);
    if (changed)
        publish(std::move(next), balance, physical, representation, *changed);
    else
        ledger = balance; // exact source/bath balance with a stationary field
    timer.mark(&ThermalWork::publishMs);
    return exported;
}
double ThermalBody::compact(double tolerance, ThermalWork *work) {
    require(tolerance >= 0 && std::isfinite(tolerance));
    Timer timer(work);
    struct Group {
        size_t count{};
        double low{}, high{}, capacity{}, energy{}, liquid{};
        bool mixed{};
        bool active{};
    };
    std::vector<Group> groups(materials->size());
    for (auto &r : *cells) {
        auto &g = groups[r.value.material];
        auto [t, liquid] = state(r.value);
        g.mixed |= g.count && g.liquid != liquid;
        g.liquid = liquid;
        g.low = g.count ? std::min(g.low, t) : t;
        g.high = g.count ? std::max(g.high, t) : t;
        g.count++;
        g.capacity += r.value.capacity;
        g.energy += r.value.joules;
        g.active |= r.active;
    }
    double spread = 0;
    std::optional<Box> changed;
    Cells next;
    bool approximate = false;
    for (size_t i = 0; i < groups.size(); i++) {
        auto &g = groups[i];
        if (g.count > 1 && !g.mixed && g.high - g.low <= tolerance) {
            spread = std::max(spread, g.high - g.low);
            approximate |= g.high != g.low;
            Box support = (*materials)[i].support;
            include(changed, support);
            next.push_back({support, {i, g.capacity, g.energy}, g.active});
        } else
            for (auto &r : *cells)
                if (r.value.material == i)
                    next.push_back(r);
    }
    timer.scratch(groups.capacity() * sizeof(Group) + next.capacity() * sizeof(HeatRegion));
    timer.mark(&ThermalWork::compactMs);
    if (changed)
        publish(std::move(next), ledger, approximate, true, *changed);
    timer.mark(&ThermalWork::publishMs);
    return spread;
}
} // namespace spatial
