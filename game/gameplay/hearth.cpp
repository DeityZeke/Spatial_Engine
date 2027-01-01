#include "hearth.hpp"
#include "records.hpp"
#include <numbers>
#include <chrono>
namespace clearing {
using namespace spatial;
namespace {
void require(bool valid) {
    if (!valid)
        throw std::invalid_argument("Invalid hearth stack");
}
constexpr double base = .25, half = .15625, rail = .4375;
} // namespace
Rigid Hearth::pose(int s, double y) const {
    require(s >= 0 && s <= shelf);
    auto size = recipe(0).support.hi;
    if (rangeKit)
        return {{(s - 1.5) * size.x, y, 3.5}};
    auto centre = s == shelf ? Vec{.34375, y, 3.75} : Vec{(s - 1) * .5, y, 3.65625};
    return {{centre.x - size.x * .5, y, centre.z - size.z * .5}};
}
ThermalMaterial Hearth::recipe(int i) const {
    if (rangeKit)
        return {{{}, {.3125, i == plate ? .0078125 : .015625, .3125}}, 7400, 490, 46, 12};
    if (forgeKit) {
        constexpr Box tile{{}, {.21875, .0078125, .15625}};
        if (i == plate)
            return {tile, 840, 2100, .25, 12, {56, 180000}};
        if (i == 2)
            return {tile, 7800, 480, 50, 12};
        return {tile, 2300, 790, 4, 12};
    }
    if (i == plate)
        return {{{}, {2 * half, .015625, 2 * half}}, 8960, 385, 390, 12};
    return {{{}, {2 * half, .0390625, 2 * half}}, 2300, 790, 4, 12};
}
unsigned Hearth::color(int i) const {
    if (rangeKit)
        return i == plate ? 0x0f49484b : 0x0f333539;
    if (forgeKit && i == 2)
        return 0x0f484650;
    if (forgeKit && i == plate)
        return 0x0ce9cb7a;
    return colors[i];
}
Hearth::Hearth(bool forge, bool range) : forgeKit(forge), rangeKit(range) {
    require(!forge || !range);
    double y = base;
    for (int i = 0; i < 4; ++i) {
        auto d = recipe(i);
        int slot = i == plate ? 2 : forgeKit && i == 2 ? 1 : 0;
        if (rangeKit) {
            slot = i == plate ? 2 : i;
            y = base + (i == plate ? recipe(0).support.hi.y : 0);
        }
        pieces[i] = std::make_shared<const MaterialAssembly>(
            SolidGeometry::boxes, first + i, pose(slot, rangeKit || !slot ? y : base), std::vector<ThermalMaterial>{d}, 0);
        y += d.support.hi.y;
    }
    refreshSurfaces();
}
Box Hearth::bounds(int i) const {
    auto &p = piece(i);
    auto o = p.body.pose().origin;
    return {o, o + p.fragments.front().support.hi};
}
ThermalState Hearth::state(int i) const {
    auto &b = piece(i).body;
    return b.state(b.field().regions.front().value);
}
double Hearth::temperature(int i) const {
    return state(i).degrees;
}
Vec Hearth::emission(int i) const {
    // Display response for the current exposure. No extra thermal source.
    double response = rangeKit ? .85 : forgeKit && i == plate ? 0 : i == plate ? .55 : forgeKit && i == 2 ? .85 : .7;
    double t = temperature(i);
    if (t <= 480 || !response)
        return {};
    // Sample Planck radiance at three wavelengths relative to 650 nm
    // at 900 C. Compress the exposure separately from the band ratios.
    auto band = [kelvin = t + 273.15](double nm) {
        constexpr double c2 = 1.4388e7; // nm K
        return std::pow(650 / nm, 5) * std::expm1(c2 / (650 * 1173.15)) / std::expm1(c2 / (nm * kelvin));
    };
    double red = band(650);
    double exposure = 2.1 * std::sqrt(red / (red + .7)) * std::min(1., (t - 480) / 60);
    // This renderer adds display values directly, including nearby spill.
    return Vec{1, std::sqrt(band(550) / red), std::sqrt(band(450) / red)} * (exposure * response);
}
int Hearth::column(int i) const {
    auto &p = piece(i).body.pose();
    for (int s = 0; s <= shelf; ++s) {
        auto expected = pose(s, p.origin.y);
        if (p.origin == expected.origin && p.x == expected.x && p.y == expected.y && p.z == expected.z)
            return s;
    }
    throw std::invalid_argument("Off hearth");
}
int Hearth::top(int s) const {
    require(s >= 0 && s <= shelf);
    int top = -1;
    for (int i = 0; i < 4; ++i)
        if (column(i) == s && (top < 0 || bounds(i).hi.y > bounds(top).hi.y))
            top = i;
    return top;
}
double Hearth::height(int s) const {
    int i = top(s);
    return i < 0 ? (s == shelf ? rail : base) : bounds(i).hi.y;
}
int Hearth::receiver() const {
    auto pad = pose(1, base).origin;
    for (int i = 0; i < 4; ++i)
        if (bounds(i).lo == pad)
            return i;
    return -1;
}
void Hearth::move(int from, int to, double *preparationMs) {
    int i = top(from);
    require(i >= 0 && from != to);
    require(!rangeKit || (i == plate && to >= 0 && to < shelf));
    auto moved = std::make_shared<MaterialAssembly>(*pieces[i]);
    moved->place(first + i, pose(to, height(to)));
    auto next = *this;
    next.pieces[i] = std::move(moved);
    next.refreshSurfaces(preparationMs);
    *this = std::move(next);
}
void Hearth::refreshSurfaces(double *preparationMs) {
    auto start = std::chrono::steady_clock::now();
    const auto emissivity = rangeKit ? std::array{.82, .82, .82, .82} :
                            forgeKit ? std::array{.9, .9, .82, .92} : std::array{.9, .9, .9, .65};
    constexpr std::array masks{Box{{-.9375, .07, 3.4375}, {.9375, base, 4.86}}};
    auto next = std::make_shared<Surfaces>(RadiantExchange(pieces, emissivity, masks));
    for (int i = 0; i < 4; i++) {
        auto &faces = next->exchange.surface(i);
        // Compact flame at the mouth, uniform over the forward hemisphere.
        // All four supports are in front of it. Thin rack rails are ideal supports.
        constexpr Vec flame{0, .75, 3.96};
        Scene blockers;
        for (unsigned j = 0; j < pieces.size(); ++j)
            if (j != unsigned(i))
                blockers.items.push_back({j, bounds(j), 0});
        double angle = 0;
        for (auto &patch : faces.patches)
            angle += visibleSolidAngle(flame, patch, blockers, 8).value();
        next->absorbed[i] = radiantBudget * emissivity[i] * angle / (2 * std::numbers::pi);
    }
    double total = 0;
    for (double watts : next->absorbed)
        total += watts;
    require(total <= radiantBudget);
    skin = std::move(next);
    if (preparationMs)
        *preparationMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}
double Hearth::solidWatts() const {
    double total = receiver() >= 0 ? power : 0;
    for (int i = 0; i < 4; ++i)
        total += radiantWatts(i);
    return total;
}
double Hearth::wallCoupling(int i, double wall) const {
    if (!rangeKit)
        return 0;
    // Close the remaining diffuse area against a single black enclosure.
    double area = .82 * surface(i).exposed;
    for (auto &link : skin->exchange.links())
        if (link.a == size_t(i) || link.b == size_t(i))
            area -= link.area;
    return RadiantExchange::Link{0, 1, std::max(0., area)}.conductance(temperature(i), wall);
}
double Hearth::wallWatts(double wall) const {
    double watts = 0;
    if (rangeKit)
        for (int i = 0; i < 4; ++i)
            watts += wallCoupling(i, wall) * (temperature(i) - wall);
    return watts;
}
Hearth::Exchange Hearth::exchange(int i, const LayeredAir &air, double boundary, bool fixed) const {
    // Preserve the 14 W/K reference for a single stone resting on the ledge.
    constexpr double side = 2 * half;
    constexpr double film = 14 / (side * side + 4 * side * .0390625);
    const auto &s = surface(i);
    double coupling = fixed ? 14 : (rangeKit ? 12. : film) * s.exposed;
    double fraction = 0;
    if (fixed) {
        auto b = bounds(i);
        fraction = std::clamp((b.hi.y - boundary) / (b.hi.y - b.lo.y), 0., 1.);
    } else if (s.exposed > 0)
        fraction = s.above(boundary) / s.exposed;
    double ambient = std::lerp(air.low.degrees, air.high.degrees, fraction);
    double t = temperature(i);
    return {coupling, ambient, coupling * fraction * (t - air.high.degrees), coupling * (t - ambient)};
}
Hearth::Reading Hearth::plateReading(const LayeredAir &air, double boundary, bool fixed,
                                     double intensity) const {
    Reading result;
    result.fraction = surface(plate).exposed / surface(plate).total;
    for (int i = 0; i < 4; i++) {
        auto bath = exchange(i, air, boundary, fixed);
        result.allToAir += bath.airWatts;
        if (i == plate)
            result.airWatts = bath.airWatts;
        for (int j = 0; j < i; j++) {
            auto g = faceConductance(bounds(i), bounds(j), recipe(i).conductivity, recipe(j).conductivity,
                                     resistance());
            double received = g * (temperature(j) - temperature(i));
            result.throughput += std::abs(received);
            if (i == plate)
                result.contactWatts += received;
        }
    }
    double pad = receiver() == plate ? intensity * power : 0;
    if (secondary)
        for (const auto &link : skin->exchange.links()) {
            double a = temperature(int(link.a)), b = temperature(int(link.b));
            double sent = link.conductance(a, b) * (a - b);
            result.pairThroughput += std::abs(sent);
            if (link.a == plate)
                result.secondaryWatts -= sent;
            if (link.b == plate)
                result.secondaryWatts += sent;
        }
    result.radiantWatts = radiantWatts(plate) * intensity;
    auto &body = piece(plate).body;
    auto forecast = body.field().regions.front().value;
    constexpr double dt = 1. / 60;
    double net = pad + result.radiantWatts + result.secondaryWatts + result.contactWatts - result.airWatts;
    net -= wallCoupling(plate, air.wall) * (temperature(plate) - air.wall);
    if (pool.kg) {
        auto preview = pool;
        net -= preview.exchange(waterOffer(dt), 0).acceptedJ / dt;
    }
    result.rate = net / forecast.capacity;
    if (recipe(plate).phase.latentJPerKg) {
        forecast.joules += dt * net;
        result.rate = (body.degrees(forecast) - temperature(plate)) / dt;
    }
    return result;
}
bool Hearth::pour() {
    if (!rangeKit || !remaining() || pool.kg + doseKg > panCapacity)
        return false;
    pool.pour(doseKg, doseC);
    ++pours;
    boiled = evaporated = 0;
    return true;
}
double Hearth::pourFrom(WaterPool &source) {
    require(rangeKit);
    auto incoming = source, pan = pool;
    auto batch = incoming.withdraw(std::min(source.kg, panCapacity - pool.kg));
    if (!batch.kg)
        return 0;
    require(!pan.receive(batch, panCapacity).kg);
    decanted.add(batch);
    source = incoming;
    pool = pan;
    boiled = evaporated = 0;
    return batch.kg;
}
Vec Hearth::waterSurface() const {
    auto b = bounds(plate);
    return {(b.lo.x + b.hi.x) / 2, b.hi.y + pool.kg / (1000 * wetArea), (b.lo.z + b.hi.z) / 2};
}
double Hearth::waterOffer(double dt) const {
    // Limit sensible exchange to two-body equilibrium even for the last drops.
    // Latent capacity can keep absorbing heat up to dry-out.
    double t = pool.degrees(), delta = temperature(plate) - t;
    double iron = piece(plate).body.field().regions.front().value.capacity;
    double liquid = pool.kg * WaterPool::specificHeat;
    double equilibrium = iron * liquid / (iron + liquid);
    double conductance = wetArea * 1800;
    if (t + iron / (iron + liquid) * delta < WaterPool::boilingC)
        return std::min(conductance * dt, equilibrium) * delta;
    return conductance * dt * delta;
}
ContactStep Hearth::step(double intensity, double dt, const LayeredAir &air, double boundary, double &highJ,
                         bool fixed, double airSpeed, double vapourDensity) {
    std::array<double, 4> ambient, coupling;
    double upper = 0;
    for (int j = 0; j < 4; j++) {
        auto q = exchange(j, air, boundary, fixed);
        ambient[j] = q.ambient;
        coupling[j] = q.coupling;
        if (rangeKit) {
            double wall = wallCoupling(j, air.wall);
            coupling[j] += wall;
            if (coupling[j])
                ambient[j] = (q.coupling * q.ambient + wall * air.wall) / coupling[j];
        }
        upper += q.upperWatts * dt;
    }
    std::array<double, 4> watts{};
    for (int j = 0; j < 4; ++j)
        watts[j] = radiantWatts(j) * intensity;
    int i = receiver();
    if (i >= 0)
        watts[i] += power * intensity;
    WaterPool next = pool;
    WaterPool::Transfer transfer{};
    if (pool.kg > 0) {
        require(airSpeed >= 0 && std::isfinite(airSpeed) && dt > 0);
        double t = pool.degrees(), delta = temperature(plate) - t;
        // Scale only sub-boiling evaporation by the local vapour deficit.
        require(vapourDensity >= 0 && std::isfinite(vapourDensity));
        double flux = .00012 * std::exp(.045 * (t - 20)) * (1 + std::sqrt(airSpeed));
        flux *= std::max(0., 1 - vapourDensity / Moisture::saturation(std::min(t, WaterPool::boilingC)));
        transfer = next.exchange(waterOffer(dt), flux * wetArea * dt);
        if (transfer.acceptedJ != 0) {
            double g = transfer.acceptedJ / (dt * delta);
            ambient[plate] = (coupling[plate] * ambient[plate] + g * t) / (coupling[plate] + g);
            coupling[plate] += g;
        }
    }
    auto result = advanceContacts(pieces, watts, dt, 0, 0, ambient, coupling,
                                  secondary ? &skin->exchange : nullptr, resistance());
    // The water is internal to this assembly. Only the remaining bath exchange
    // belongs to room air and walls. The atmosphere receives the vapour separately.
    result.exported -= transfer.acceptedJ;
    pool = next;
    boiled = transfer.boiledKg / dt;
    evaporated = transfer.evaporatedKg / dt;
    highJ = upper;
    return result;
}
save::Bytes Hearth::encode() const {
    save::Bytes out{'H', 'O', 'T', 1};
    if (forgeKit)
        out = {'F', 'R', 'G', 1};
    if (rangeKit)
        out = {'R', 'N', 'G', std::uint8_t(decanted.kg ? 3 : 2)};
    for (auto &p : pieces) {
        auto data = MaterialCheckpoint{*p, 0, {}}.encode();
        require(data.size() <= 65535);
        out.push_back(std::uint8_t(data.size()));
        out.push_back(std::uint8_t(data.size() >> 8));
        out.insert(out.end(), data.begin(), data.end());
    }
    if (rangeKit) {
        records::Writer w;
        w.put(idealContact);
        w.put(pours);
        for (double x : {pool.kg, pool.joules, pool.exportedKg, pool.exportedJ, boiled, evaporated})
            w.real(x);
        if (decanted.kg) {
            w.real(decanted.kg);
            w.real(decanted.joules);
        }
        out.insert(out.end(), w.data.begin(), w.data.end());
    }
    return out;
}
Hearth Hearth::decode(std::span<const std::uint8_t> data) {
    require(data.size() >= 4);
    auto version = data[3];
    bool forge = data[0] == 'F' && data[1] == 'R' && data[2] == 'G';
    bool range = data[0] == 'R' && data[1] == 'N' && data[2] == 'G';
    require(range || forge || (data[0] == 'H' && data[1] == 'O' && data[2] == 'T'));
    Hearth next(forge, range);
    require(version == 1 || (range && (version == 2 || version == 3)));
    data = data.subspan(4);
    for (int i = 0; i < 4; ++i) {
        require(data.size() >= 2);
        size_t n = data[0] + 256u * data[1];
        data = data.subspan(2);
        require(n <= data.size());
        auto state = MaterialCheckpoint::decode(data.first(n));
        data = data.subspan(n);
        auto &m = state.material;
        auto &p = m.solid();
        auto expected = next.recipe(i);
        require(state.ticks == 0 && state.application.empty() && m.highWater() == first + i &&
                p.body.field().domain == first + i && p.body.referenceC() == 0 &&
                p.body.field().regions.size() == 1 && m.geometry() == SolidGeometry::boxes &&
                m.pieces().empty() && m.definitions().size() == 1 && p.fragments.size() == 1 &&
                p.fragments.front().support == expected.support);
        auto d = m.definitions().front();
        require(d.support == expected.support && d.initial == expected.initial &&
                d.density == expected.density && d.specificHeat == expected.specificHeat &&
                d.conductivity == expected.conductivity && d.phase == expected.phase);
        next.pieces[i] = std::make_shared<const MaterialAssembly>(std::move(m));
    }
    if (range && version >= 2) {
        records::Reader r{data};
        auto ideal = r.get();
        next.pours = r.get();
        require(ideal <= 1 && next.pours <= doses);
        next.idealContact = ideal != 0;
        next.pool = {r.real(), r.real(), r.real(), r.real()};
        next.pool.validate();
        next.boiled = r.real();
        next.evaporated = r.real();
        if (version == 3) {
            next.decanted = {r.real(), r.real()};
            next.decanted.validate();
        }
        require(next.boiled >= 0 && next.evaporated >= 0 && std::isfinite(next.vapourRate()) &&
                next.pool.kg <= panCapacity &&
                std::abs(next.pool.kg + next.pool.exportedKg - doseKg * next.pours - next.decanted.kg) < 1e-9);
        data = r.rest;
    } else if (range)
        next.idealContact = true;
    require(data.empty());
    std::array<int, 4> order{0, 1, 2, 3};
    std::sort(order.begin(), order.end(),
              [&](int i, int j) { return next.bounds(i).lo.y < next.bounds(j).lo.y; });
    std::array<double, 4> levels{base, base, base, rail};
    for (int i : order) {
        if (range)
            require(i == plate ? next.column(i) < shelf : next.column(i) == i);
        auto &level = levels[next.column(i)];
        auto b = next.bounds(i);
        require(b.lo.y == level);
        level = b.hi.y;
    }
    next.refreshSurfaces();
    return next;
}
} // namespace clearing
