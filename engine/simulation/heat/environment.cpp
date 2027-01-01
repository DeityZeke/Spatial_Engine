#include "environment.hpp"
#include "inlets.hpp"
#include "exchange.hpp"
#include "pressure.hpp"
#include <chrono>
#include <type_traits>

namespace spatial {
namespace {
void require(bool valid) {
    if (!valid)
        throw std::invalid_argument("invalid environmental inputs");
}
bool positive(double v) {
    return v > 0 && std::isfinite(v);
}
bool fraction(double v) {
    return v >= 0 && v <= 1;
}
} // namespace
Reaction react(const Combustion &m, double oxygen, bool ignited, double supply) {
    require(fraction(oxygen) && fraction(supply) && fraction(m.cutoff) && fraction(m.full) &&
            m.cutoff < m.full && m.watts >= 0 && m.smokeRate >= 0 && m.oxygenRate >= 0 &&
            std::isfinite(m.watts + m.smokeRate + m.oxygenRate));
    double intensity = ignited ? supply * std::clamp((oxygen - m.cutoff) / (m.full - m.cutoff), 0., 1.) : 0.;
    return {intensity, intensity * m.watts, intensity * m.smokeRate, intensity * m.oxygenRate};
}
Burn planBurn(const Combustion &m, double oxygen, bool ignited, double available, double dt,
              double maxOxygenRate) {
    require(positive(dt) && available >= 0 && std::isfinite(available) && m.watts > 0 && maxOxygenRate >= 0);
    auto full = react(m, oxygen, ignited, 1);
    double air = full.oxygenRate > maxOxygenRate ? maxOxygenRate / full.oxygenRate : 1.;
    double demand = full.watts * air * dt;
    require(std::isfinite(demand));
    double supply = available == 0 ? 0 : demand > available ? air * (available / demand) : air;
    return {supply, available - std::min(available, demand), react(m, oxygen, ignited, supply)};
}
double Profile::boundary(const LayeredAir &room) const {
    require(positive(area) && std::isfinite(base) && positive(room.low.volume) && positive(room.high.volume));
    return base + room.low.volume / area;
}
AirSample sampleAir(const LayeredAir &room, Profile p, double elevation) {
    require(positive(p.blend) && std::isfinite(elevation));
    double t = std::clamp(.5 + (elevation - p.boundary(room)) / (2 * p.blend), 0., 1.);
    return {std::lerp(room.low.degrees, room.high.degrees, t),
            std::lerp(room.low.oxygenFraction, room.high.oxygenFraction, t),
            std::lerp(room.low.density(), room.high.density(), t)};
}
double AirSample::transmission(double extinction, double metres) const {
    require(smoke >= 0 && extinction >= 0 && metres >= 0 && std::isfinite(smoke + extinction + metres));
    return std::exp(-extinction * smoke * metres);
}
namespace {
double hydrostatic(const LayeredAir &room, const Environment &env, double y) {
    const double level = env.profile.boundary(room);
    auto lift = [&](double degrees) { return 9.81 * (degrees - env.outside) / (273.15 + degrees); };
    return lift(room.low.degrees) * (std::min(y, level) - env.profile.base) +
           lift(room.high.degrees) * std::max(0., y - level);
}
std::vector<AirPort> pressures(const LayeredAir &room, const Environment &env, Flow &d,
                               const Rigid &pose = {}) {
    const auto &source = env.source;
    require(!source.exhaust || *source.exhaust < env.vents.size());
    require(fraction(source.lowHeatShare) && fraction(source.thermalLift) && source.captureFlow >= 0 && source.stackLift >= 0 &&
            std::isfinite(source.captureFlow + source.stackLift + length(env.wind)) &&
            env.outside > -273.15 && room.low.degrees > -273.15 && room.high.degrees > -273.15);
    d.fire = react(source.model, (source.upper ? room.high : room.low).oxygenFraction, source.ignited,
                   source.supply);
    std::vector<AirPort> ports;
    for (size_t i = 0; i < env.vents.size(); i++) {
        auto &[a, n, offset] = env.vents[i];
        require(std::abs(length(n) - 1) < 1e-9 && (n.y == 0 || std::abs(n.y) == 1) && a.top >= a.bottom &&
                std::isfinite(length(a.centre) + std::abs(a.bottom) + std::abs(a.top) + std::abs(offset)));
        double speed = -dot(n, pose.localDirection(env.wind));
        double stack =
            source.exhaust == i ? 9.81 * (a.centre.y - a.top) *
                                     (d.fire.intensity * source.stackLift + source.thermalLift) : 0;
        ports.push_back({a.area, .5 * speed * std::abs(speed) - hydrostatic(room, env, a.centre.y) - stack});
    }
    d.bands.resize(ports.size());
    return ports;
}
void exterior(const LayeredAir &room, const Environment &env, Flow &d) {
    const auto &source = env.source;
    const double level = env.profile.boundary(room);
    // The pressure solve retains the signs of both bands. Split a band cut
    // by the interface in proportion to its clear vertical span.
    d.release.resize(d.bands.size());
    for (size_t index = 0; index < d.bands.size(); ++index) {
        const auto &[a, normal, offset] = env.vents[index];
        double rate = d.bands[index];
        double below = a.top > a.bottom ? std::clamp((level - a.bottom) / (a.top - a.bottom), 0., 1.)
                                        : double(a.centre.y < level);
        d.low.add(rate * below);
        d.high.add(rate * (1 - below));
        // Use precisely the donor concentrations that will leave the layer
        // in this step. Opposed bands must never cancel tracer export.
        double low = std::max(0., -rate) * below * room.low.density();
        double high = std::max(0., -rate) * (1 - below) * room.high.density();
        double split = std::clamp(level, a.bottom, a.top);
        double height = a.top - a.bottom;
        bool shaft = normal.y != 0;
        double width = shaft ? std::sqrt(a.area) : height > 0 ? a.area / height : 0;
        Vec origin = a.centre;
        if (shaft)
            origin = origin + normal * offset;
        else if (low + high > 0) {
            // Hot exhaust curls upward as it crosses the reveal. Keep the
            // source inside the donor span even for a partially opened sash.
            origin.y =
                (low * std::lerp(a.bottom, split, .78) + high * std::lerp(split, a.top, .78)) / (low + high);
        }
        d.release[index] = {origin, low + high, normal, width, rate > 0 ? rate / a.area : 0., height};
        if (rate <= 0)
            continue;
        // Sample each receiving layer separately on the exterior face.
        Vec across = ventTangent(normal);
        auto sample = [&](double flow, double bottom, double top, bool upper) {
            if (flow <= 0)
                return;
            for (double u : {-.333333333333, 0., .333333333333})
                for (double v : {.25, .75}) {
                    Vec point = origin + across * (width * u);
                    if (shaft)
                        point.z += (v - .5) * width;
                    else {
                        point = point + normal * offset;
                        point.y = std::lerp(bottom, top, v);
                    }
                    d.incoming.push_back({point, flow / 6, upper});
                }
        };
        sample(rate * below, a.bottom, split, false);
        sample(rate * (1 - below), split, a.top, true);
    }

    d.exchange = d.low.in + d.high.in;
    if (source.exhaust) {
        auto i = *source.exhaust;
        double demand = source.captureFlow * d.fire.intensity;
        if (demand > 0)
            d.captured = std::clamp(-d.bands[i] / demand, 0., 1.);
        d.release[i].rate += d.fire.smokeRate * d.captured;
    }
}

// Split at both old interfaces. This preserves vertical overlap even if
// a low donor spills into both layers of its neighbour.
void route(const AirLink &link, double rate, std::span<const Region> sites, NetworkFlow &result) {
    const auto &[a, b, band, peer] = link;
    if (rate == 0)
        return;
    auto level = [&](size_t i) {
        return sites[i].inputs.profile.boundary(sites[i].state.room) +
               (sites[i].pose().origin.y - sites[a].pose().origin.y);
    };
    size_t src = rate > 0 ? a : b, dst = rate > 0 ? b : a;
    double donor = level(src), receiver = level(dst);
    const auto &room = sites[src].state.room;
    auto &out = result.rooms[src], &in = result.rooms[dst];
    std::array cuts{band.bottom, std::clamp(donor, band.bottom, band.top),
                    std::clamp(receiver, band.bottom, band.top), band.top};
    std::sort(cuts.begin(), cuts.end());
    for (int i = 1; i < 4; i++) {
        if (cuts[i] == cuts[i - 1])
            continue;
        double q = std::abs(rate) * ((cuts[i] - cuts[i - 1]) / (band.top - band.bottom));
        bool low = cuts[i] <= donor;
        (low ? out.low : out.high).out += q;
        (cuts[i] <= receiver ? in.lowFeed : in.highFeed).add(low ? room.low : room.high, q);
    }
}
} // namespace
Flow airflow(const LayeredAir &room, const Environment &env) {
    Flow d{};
    auto ports = pressures(room, env, d);
    d.pressure = balanceAir(ports, d.bands);
    exterior(room, env, d);
    return d;
}
Rigid Region::pose() const {
    if (!snapshot) {
        require(!domain);
        Rigid frame{translation};
        frame.validate();
        return frame;
    }
    require(domain && length(translation) == 0 && snapshot->get(domain).geometry == inputs.obstacles);
    auto &frame = snapshot->world(domain);
    require(length(frame.y - Vec{0, 1, 0}) <= 1e-12);
    return frame;
}
NetworkFlow networkAirflow(std::span<const Region> sites, std::span<const AirLink> links) {
    NetworkFlow result;
    std::vector<Rigid> poses;
    for (auto &site : sites) {
        require(site.snapshot == sites.front().snapshot);
        poses.push_back(site.pose());
    }
    result.rooms.resize(sites.size());
    std::vector<bool> connected(sites.size());
    std::vector<PressureEdge> edges;
    for (auto &[a, b, band, peer] : links) {
        require(a < sites.size() && b < sites.size() && a != b && positive(band.area) &&
                band.bottom < band.top && std::isfinite(band.top - band.bottom) &&
                std::isfinite(length(band.centre)) && band.centre.y >= band.bottom &&
                band.centre.y <= band.top);
        connected[a] = connected[b] = true;
        if (sites[a].snapshot || peer)
            require(peer && length(poses[a].relativeTo(poses[b]).point(band.centre) - *peer) < 1e-7);
        auto head = [&](size_t i) {
            double y = band.centre.y + (poses[a].origin.y - poses[i].origin.y);
            return hydrostatic(sites[i].state.room, sites[i].inputs, y);
        };
        edges.push_back({a + 1, b + 1, band.area, head(a) - head(b)});
    }
    for (size_t i = 0; i < sites.size(); i++) {
        auto &r = sites[i];
        auto &flow = result.rooms[i];
        auto ports = pressures(r.state.room, r.inputs, flow, poses[i]);
        if (!connected[i]) {
            flow.pressure = balanceAir(ports, flow.bands);
            exterior(r.state.room, r.inputs, flow);
            continue;
        }
        for (auto p : ports)
            edges.push_back({0, i + 1, p.area, p.head});
    }
    if (links.empty())
        return result;
    auto solved = balanceNetwork(sites.size(), edges);
    size_t first = links.size();
    for (size_t i = 0; i < sites.size(); i++)
        if (connected[i]) {
            auto &d = result.rooms[i];
            d.pressure = solved.pressure[i + 1];
            for (auto &q : d.bands)
                q = solved.rate[first++];
            exterior(sites[i].state.room, sites[i].inputs, d);
        }
    result.links.assign(solved.rate.begin(), solved.rate.begin() + links.size());
    for (size_t i = 0; i < links.size(); i++)
        route(links[i], result.links[i], sites, result);
    for (auto &d : result.rooms) {
        d.low.in += d.lowFeed.volume;
        d.high.in += d.highFeed.volume;
        d.exchange = d.low.in + d.high.in;
    }
    return result;
}
namespace {
void advanceRoom(Atmosphere &state, const Environment &env, const Flow &rates, double dt) {
    auto &room = state.room;
    const auto &c = env.circulation;
    require(positive(c.coolTime) && positive(c.hotTime) && positive(env.minVolume) && c.rise >= 0 &&
            c.spillRise >= 0 && c.mixing >= 0 && c.flowMix >= 0 && c.thermalMix >= 0);
    auto [intensity, power, source, oxygen] = rates.fire;
    double capture = rates.captured;
    double rise = intensity * (c.rise + c.spillRise * (1 - capture));
    double sink = (room.high.volume - env.minVolume) / std::lerp(c.coolTime, c.hotTime, intensity);
    double mixing = c.mixing + c.flowMix * rates.exchange +
                    c.thermalMix * std::sqrt(std::max(0., room.low.degrees - room.high.degrees));
    double share = env.source.lowHeatShare;
    auto loss = room.advance(
        {rates.low, rates.high, env.outside, rise, sink, mixing, power * share + env.lowExchangeWatts,
         power * (1 - share) + env.highExchangeWatts, source * (1 - capture), env.oxygen,
         env.source.upper ? 0. : oxygen, env.source.upper ? oxygen : 0., rates.lowFeed, rates.highFeed,
         env.wallExchangeWatts},
        env.shell, env.minVolume, dt);
    state.seconds += dt;
    state.emitted += source * dt;
    state.exhausted += source * capture * dt + loss.smoke;
    state.returned += dt * (rates.lowFeed.smoke + rates.highFeed.smoke);

    state.heated += power * dt;
    state.exchanged += (env.lowExchangeWatts + env.highExchangeWatts + env.wallExchangeWatts) * dt;
    state.ventilated += loss.ventilation;
    state.lost += loss.joules;
    state.oxygenIn += loss.oxygenIn;
    state.oxygenOut += loss.oxygenOut;
    state.oxygenUsed += loss.oxygenUsed;
}
ObstacleField sharedField(std::span<const Region> sites) {
    ObstacleField field;
    for (size_t i = 0; i < sites.size(); i++) {
        for (size_t j = 0; j < i; j++)
            require(&sites[j].state != &sites[i].state);
        require(sites[i].snapshot == sites.front().snapshot);
        auto pose = sites[i].pose();
        if (!sites[i].snapshot)
            field.add(sites[i].inputs.obstacles, pose.origin);
    }
    if (!sites.empty() && sites.front().snapshot)
        return sites.front().snapshot->obstacles();
    return field;
}
} // namespace
double outdoorDensity(std::span<const Region> sites, Vec point) {
    require(std::isfinite(length(point)));
    auto field = sharedField(sites);
    double total = 0;
    for (auto &site : sites) {
        auto offset = site.state.plumes.storageOrigin(site.pose().origin);
        for (auto &p : site.state.plumes.clouds)
            total += p.density(point - offset, field, offset);
    }
    return total;
}
void advanceAtmospheres(std::span<const Region> sites, double dt) {
    advanceAtmospheres(sites, dt, {});
}
void advanceAtmospheres(std::span<const Region> sites, double dt, std::span<const AirLink> links,
                        AtmosphereWork *totals, OutdoorSearch search) {
    require(positive(dt));
    using Clock = std::chrono::steady_clock;
    auto last = totals ? Clock::now() : Clock::time_point{};
    auto mark = [&](double &counter) {
        if (!totals)
            return;
        auto next = Clock::now();
        counter += std::chrono::duration<double, std::milli>(next - last).count();
        last = next;
    };
    auto work = totals ? *totals : AtmosphereWork{};
    std::vector<Atmosphere> next;
    std::vector<Inlet> samples;
    auto obstacles = sharedField(sites);
    bool indexed = search != OutdoorSearch::exhaustive;
    if (indexed)
        obstacles.indexPlacements();
    auto field = std::make_shared<const ObstacleField>(std::move(obstacles));
    next.reserve(sites.size());
    mark(work.setupMs);
    auto flows = networkAirflow(sites, links).rooms;
    mark(work.airflowMs);
    for (unsigned i = 0; i < sites.size(); i++) {
        const auto &site = sites[i];
        next.push_back(site.state);
        auto &rates = flows[i];
        advanceRoom(next.back(), site.inputs, rates, dt);
        auto pose = site.pose();
        for (auto &sample : rates.incoming) {
            sample.point = pose.point(sample.point);
            sample.destination += 2 * i;
        }
        if (!i)
            samples = std::move(rates.incoming);
        else
            samples.insert(samples.end(), rates.incoming.begin(), rates.incoming.end());
    }
    // Sample all rooms against the previous outdoor state. An exhaust parcel
    // emitted this step cannot be inhaled or re-exported in that same step.
    mark(work.roomsMs);
    work.samples += samples.size();
    // Samples are shared by every pool. Preserve validation for an all-empty
    // step without rescanning the full inlet list for each idle emitter.
    std::optional<InletIndex> index;
    if (search == OutdoorSearch::shared &&
        std::any_of(next.begin(), next.end(), [](auto &a) { return !a.plumes.clouds.empty(); }))
        index.emplace(samples, dt);
    else if (indexed)
        validateCollection(std::span<Puff>{}, samples, dt, {});
    for (size_t i = 0; i < sites.size(); ++i) {
        auto &plumes = next[i].plumes;
        if (indexed && plumes.clouds.empty())
            continue;
        work.clouds += plumes.clouds.size();
        auto origin = plumes.storageOrigin(sites[i].pose().origin);
        auto pairs = plumes.clouds.size() * samples.size();
        work.pairs += pairs;
        if (index) {
            auto counts = index->collect(std::span(plumes.clouds), origin, *field);
            work.candidates += counts.candidates;
        } else if (indexed) {
            auto counts = collectFiltered(std::span(plumes.clouds), samples, dt, origin, *field);
            work.candidates += counts.candidates;
        } else {
            collect(std::span(plumes.clouds), samples, dt, origin, *field);
            work.candidates += pairs;
        }
    }
    for (auto &s : samples) {
        auto &w = next.at(s.destination / 2);
        (s.destination % 2 ? w.room.high : w.room.low).smoke += s.received;
        w.returned += s.received;
        w.collected += s.received;
    }

    mark(work.collectMs);
    for (size_t i = 0; i < sites.size(); i++) {
        auto &env = sites[i].inputs;
        next[i].plumes.tickShared(flows[i].release, env.drift, env.aerosol, field, dt, sites[i].pose());
    }
    // Only no-throw moves after every required update has succeeded.
    static_assert(std::is_nothrow_move_assignable_v<Atmosphere>);
    for (size_t i = 0; i < sites.size(); i++)
        sites[i].state = std::move(next[i]);
    mark(work.driftMs);
    if (totals)
        *totals = work;
}
} // namespace spatial
