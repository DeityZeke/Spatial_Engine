#include "clearing.hpp"
#include "records.hpp"

namespace clearing {
namespace {
using records::valid;
constexpr unsigned legacy = 0x02544f48, timber = 0x03544f48, area = 0x04544f48, directOnly = 0x05544f48,
                   mutual = 0x06544f48, rangeVersion = 0x07544f48, wet = 0x08544f48, runoff = 0x09544f48,
                   hydraulic = 0x0a544f48, modularWall = 0x0b544f48, wallHeat = 0x0c544f48;
} // namespace
save::Bytes World::saveCabin(Vec origin) const {
    valid(stove.has_value());
    records::Writer w;
    auto block = [&](const save::Bytes &part) {
        w.put(unsigned(part.size()));
        w.data.insert(w.data.end(), part.begin(), part.end());
    };
    block(stove->encode());
    block(workshop.encode());
    if(panel) {
        valid(range());
        block(MaterialCheckpoint{*panel,0,{}}.encode());
        w.real(panelToRoom);
        w.real(panelToOutside);
    }
    for (bool on : {opened, burning, lit, damper, raining, windy, reversed, day, canopy})
        w.put(on);
    w.put(unsigned(sash));
    w.put(windowSteps);
    w.put(rack);
    w.real(starterJ);
    wood.write(w);
    w.put(fixedCooling);
    w.put(stove->radiant);
    w.put(stove->secondary);
    w.real(contact.radiated);
    valid(shutter >= 0 && shutter <= 8);
    w.put(shutter);
    w.put(legacyOxygen);
    if (range()) {
        moisture.validate();
        for (double value : {moisture.vapourKg, moisture.vapourJ, moisture.filmKg, moisture.surfaceJ,
                             moisture.netOutKg, moisture.netOutJ})
            w.real(value);
        vessels.validate();
        for (auto slot : vessels.slots)
            w.put(slot);
        for (auto &cup : vessels.cups)
            for (double value : {cup.kg, cup.joules, cup.exportedKg, cup.exportedJ})
                w.real(value);
        for (auto batch : {vessels.travelling, vessels.missed, vessels.overflow, vessels.rainIn}) {
            w.real(batch.kg);
            w.real(batch.joules);
        }
        w.real(vessels.dripRate);
        w.real(vessels.rainRate);
        w.real(vessels.reservoir.kg);
        w.real(vessels.reservoir.joules);
        w.put(vessels.valve);
        w.put(vessels.board);
        w.real(vessels.dischargeRate);
    }
    w.real(water);
    w.real(spilled);
    w.put(unsigned(contact.links));
    w.real(contact.conducted);
    w.real(contact.supplied);
    w.real(contact.exported);
    w.real(plateRate);
    auto &a = airState;
    for (auto &layer : {a.room.low, a.room.high}) {
        w.real(layer.volume);
        w.real(layer.degrees);
        w.real(layer.smoke);
        w.real(layer.oxygenFraction);
    }
    for (double x : {a.room.wall, a.seconds, a.emitted, a.exhausted, a.returned, a.collected, a.heated,
                     a.lost, a.oxygenIn, a.oxygenOut, a.oxygenUsed, a.exchanged, a.ventilated})
        w.real(x);
    a.plumes.writeStationary(w, origin);
    valid(w.data.size() <= save::maxBytes - 8);
    records::Writer file;
    file.put(panel ? wallHeat : range() ? hydraulic : rangeVersion);
    file.put(records::checksum(w.data));
    file.data.insert(file.data.end(), w.data.begin(), w.data.end());
    return std::move(file.data);
}

World World::loadCabin(records::View bytes, Vec eye, Style style, std::optional<Vec> lot, unsigned deliveredQuarters) {
    records::Reader r{bytes};
    auto version = r.get();
    valid(bytes.size() <= save::maxBytes &&
          (version == wallHeat || version == modularWall || version == hydraulic || version == runoff || version == wet || version == rangeVersion || version == mutual || version == directOnly ||
           version == area || version == timber || version == legacy));
    auto hash = r.get();
    valid(hash == records::checksum(r.rest));
    World next;
    next.stove = Hearth::decode(r.take(r.get()));
    next.workshop = Workshop::decode(r.take(r.get()), eye);
    if(version>=modularWall) {
        valid(lot.has_value());
        next.panel=Panel::restore(r.take(r.get()),version==modularWall);
        if(version==wallHeat) {
            next.panelToRoom=r.real();
            next.panelToOutside=r.real();
        }
        double scale=1+std::abs(next.panelToRoom)+std::abs(next.panelToOutside);
        valid(std::isfinite(scale) && std::abs(next.panel->budget().exported-next.panelToRoom-
                                              next.panelToOutside)<1e-8*scale);
    }
    for (auto flag : {&next.opened, &next.burning, &next.lit, &next.damper, &next.raining, &next.windy,
                      &next.reversed, &next.day, &next.canopy}) {
        auto bit = r.get();
        valid(bit <= 1);
        *flag = bit != 0;
    }
    auto sash = r.get(), steps = r.get();
    valid(sash <= 2 && steps <= 4 && (sash == 0 || steps == 2));
    next.sash = Sash(sash);
    next.windowSteps = int(steps);
    next.rack = r.get();
    next.starterJ = r.real();
    if (version != legacy)
        next.wood = Timber::read(r);
    auto fixed = version >= area ? r.get() : 1u;
    valid(fixed <= 1);
    next.fixedCooling = fixed != 0;
    auto direct = version >= directOnly ? r.get() : 0u;
    valid(direct <= 1);
    next.stove->radiant = direct != 0;
    auto secondary = version >= mutual ? r.get() : 0u;
    valid(secondary <= 1);
    next.stove->secondary = secondary != 0;
    double radiated = version >= mutual ? r.real() : 0;
    if (version >= rangeVersion) {
        auto opening = r.get(), accelerated = r.get();
        valid(opening <= 8 && accelerated <= 1);
        next.shutter = int(opening);
        next.legacyOxygen = accelerated != 0;
    }
    auto &m = next.moisture;
    if (version >= wet) {
        valid(next.range());
        double expected = m.vapourKg + next.stove->water().exportedKg + .25*deliveredQuarters;
        m = {r.real(), r.real(), r.real(), r.real(), r.real(), r.real()};
        m.validate();
        auto &v = next.vessels;
        if (version >= runoff) {
            for (auto &slot : v.slots)
                slot = r.get();
            for (auto &cup : v.cups)
                cup = {r.real(), r.real(), r.real(), r.real()};
            for (auto batch : {&v.travelling, &v.missed, &v.overflow, &v.rainIn})
                *batch = {r.real(), r.real()};
            v.dripRate = r.real();
            v.rainRate = r.real();
            if (version >= hydraulic) {
                v.reservoir = {r.real(), r.real()};
                v.valve = r.get();
                auto board = r.get();
                valid(board <= 1);
                v.board = board != 0;
                v.dischargeRate = r.real();
            } else
                valid(v.slots[0] <= WaterKit::yard && v.slots[1] <= WaterKit::yard);
            v.validate();
        }
        double actual = m.vapourKg + m.filmKg + m.netOutKg + v.accountedKg() + next.stove->fromVessels().kg;
        valid(next.glassC() <= 100 && std::abs(actual - expected) < 1e-8);
    } else if (next.range()) {
        // Historical pan emissions already left the simulation.
        m.netOutKg = next.stove->water().exportedKg;
        m.netOutJ = next.stove->water().exportedJ;
    }
    valid(radiated >= 0);
    next.water = r.real();
    next.spilled = r.real();
    next.contact = {r.get(), r.real(), r.real(), r.real(), radiated};
    next.plateRate = r.real();
    valid(next.contact.links <= 3 && next.contact.conducted >= 0 && next.contact.supplied >= 0);
    valid(next.rack < charges && next.starterJ >= 0 && next.starterJ <= (charges - next.rack) * chargeJ &&
          (!next.burning || next.fuelJ() > 0) && next.water >= 0 && next.water <= capacity &&
          next.spilled >= 0);
    auto &a = next.airState;
    for (auto layer : {&a.room.low, &a.room.high}) {
        *layer = {r.real(), r.real(), r.real(), r.real()};
        valid(layer->volume >= minVolume && layer->degrees >= -273.15 && layer->smoke >= 0 &&
              layer->oxygenFraction >= 0 && layer->oxygenFraction <= 1);
    }
    for (auto value :
         {&a.room.wall, &a.seconds, &a.emitted, &a.exhausted, &a.returned, &a.collected, &a.heated, &a.lost,
          &a.oxygenIn, &a.oxygenOut, &a.oxygenUsed, &a.exchanged, &a.ventilated})
        *value = r.real();
    valid(std::abs(a.room.volume() - 75) < 1e-8 && a.room.wall >= -273.15 && a.seconds >= 0 &&
          a.emitted >= 0 && a.exhausted >= 0 && a.returned >= 0 && a.collected >= 0 && a.heated >= 0 &&
          a.oxygenIn >= 0 && a.oxygenOut >= 0 && a.oxygenUsed >= 0);
    auto view = build(style, next, lot ? Layout::village : Layout::clearing);
    for (auto &b : view.blockers)
        valid(
            !(eye.x > b.lo.x - .22 && eye.x < b.hi.x + .22 && eye.z > b.lo.z - .22 && eye.z < b.hi.z + .22));
    ObstacleField field;
    auto origin = lot.value_or(Vec{});
    field.add(view.air.obstacles, origin);
    a.plumes = Plumes::readStationary(r, portCount, next.settings(view.air).aerosol, std::move(field), origin);
    valid(r.rest.empty());
    return next;
}
} // namespace clearing
