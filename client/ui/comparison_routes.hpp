#pragma once
#include <string_view>

namespace clearing::ui {
// The established local controls keep their own bounded worlds and checkpoints.
// These entries dispatch the real interactive scenarios in the same process.
// Shared stations come directly from the server's versioned definitions.
struct Comparison {
    const char *section, *title, *argument, *ids, *hint;
};
inline constexpr Comparison comparisons[] = {
    {"Terrain and water", "Riverlands survey", "--terrain", "LAND-01..07   WATER-17,18,20..29",
     "Open the map with Backtick. Page Down visits the wet chamber. Z visits the cascade."},
    {"Terrain and water", "Dry formations", "--geography", "LAND-08,10,12",
     "Press 6 then F to compare a ridge and a valley. Dry geology with its own save."},
    {"Terrain and water", "Natural water", "--natural-water-lab", "WATER-11..16",
     "Try 6 for a channel, 7 for a float tank, 8 for a finite basin or 9 for drifting timber."},
    {"Terrain and water", "Falling stream", "--spill-lab", "WATER-07",
     "P releases water. Check the tank, stream, pools and overflow together."},
    {"Terrain and water", "Pipe transport", "--pipe-lab", "WATER-09",
     "P starts the warm pulse. Compare net flow with total displacement."},

    {"Geometry and materials", "Asset inspection", "--assets", "GEO-06,07   VIEW-03,04",
     "1 to 7 choose a view. B changes the drawing path. L toggles shadows."},
    {"Geometry and materials", "Stove yard", "--yard", "GEO-08   VIEW-05",
     "Inspect 100 instances. Cuts autosave. Z restores the selected stove."},
    {"Geometry and materials", "Masonry arch", "--sculpt", "GEO-12",
     "4 frames a pier. X cuts. Z restores the original arch."},
    {"Geometry and materials", "Sculpted oak", "--sculpt-tree", "GEO-12   MAT-10",
     "4 frames the knot. X scoops. Y packs or unpacks. Z restores the tree."},
    {"Geometry and materials", "Oak control", "--sculpt-tree-g2", "GEO-12",
     "Compare the earlier oak against the current sculpt. Uses a separate save slot."},

    {"Buildings and sound", "Woodland clearing", "--clearing", "FIRE-01,03   MAT-05,06   SND-01,02",
     "W approaches the cabin. E opens the door. F lights the fire. Q builds. F7 mutes sound."},
    {"Buildings and sound", "Twenty houses", "--village", "FIRE-08",
     "Move between houses while the pans heat. F5 saves and F9 restores the village."},
    {"Buildings and sound", "Modular cabin", "--modular-cabin", "GEO-09",
     "Explore the cabin. F6 changes the visibility method for its assembled parts."},
    {"Buildings and sound", "Modular village", "--modular-village", "VIEW-06",
     "F1 frames the settlement. F6 compares visibility methods."},
    {"Buildings and sound", "Night lighting", "--night-village", "VIEW-07",
     "F11 cycles lighting methods. The checkpoint is shared with the modular village."},
    {"Buildings and sound", "Removable wall", "--wall-trial", "GEO-10   MAT-07",
     "Space moves the panel. P resumes. Inspect the opening and the air exchange."},

    {"Air and combustion", "Atmosphere comparison", "--air-lab", "AIR-06,07,09,16..18   STEP-08",
     "Q cycles the three live models. Compare the fire in a sealed box and after a breach."},
    {"Air and combustion", "Chimney draft", "--draft", "AIR-01,02",
     "Build an enclosure around the fire. Compare openings and the vented shaft."},
    {"Air and combustion", "Wood fire", "--wood-fire", "FIRE-09",
     "P pauses the burn. M moves between fuel bundles with different moisture content."},
    {"Air and combustion", "Two cabins on a ridge", "--ridge", "FIRE-06,07",
     "X removes screen boards. B reverses the wind. Watch smoke cross between cabins."},

    {"Heat and phase", "Hot block", "--thermal-lab", "HEAT-01   MAT-01",
     "P pauses. X cuts or rejoins a piece. V cycles heat, size and activity."},
    {"Heat and phase", "Heat array", "--heat-array", "HEAT-02",
     "Click a plate to heat it. V compares selective work with a full sweep."},
    {"Heat and phase", "Cast-iron range", "--range", "HEAT-09   WATER-01..05   SND-03,04",
     "Drag the air slider. Boil water, collect condensate and reuse it at the stove."},
    {"Heat and phase", "Forge", "--forge", "HEAT-08   VIEW-08",
     "P resumes. Melt wax with the heat stored in the iron after the fire goes out."},
    {"Heat and phase", "Afterheat", "--afterheat", "HEAT-07",
     "P resumes. Inspect heat transfer across the gap from hot stone to copper."},
    {"Heat and phase", "Copper shielding", "--copper", "HEAT-05,06",
     "Compare heating and cooling with exposed and shielded copper."},

    {"Impact and machinery", "Impact and fracture", "--impact-lab", "RIG-05..10",
     "5 then J compares strikes. 9 tests rolling. 0 then P and B splits a spinning beam."},
    {"Impact and machinery", "Block supports", "--block-lab", "RIG-01",
     "P runs the trial. T slows time. Tab selects a different sample."},
    {"Impact and machinery", "Rolling traction", "--traction-lab", "RIG-02",
     "P starts the trial. Compare slipping and reversal of the two stones."},
    {"Impact and machinery", "Flywheel", "--mechanical-lab", "DRIVE-01",
     "P starts the shaft. Compare acceleration, coasting and braking."},
    {"Impact and machinery", "Gear ratios", "--gear-lab", "DRIVE-02",
     "P starts the pair. G changes gearing. Space toggles drive."},
    {"Impact and machinery", "Tooth contact", "--contact-lab", "DRIVE-03,04",
     "P runs both shafts. M removes teeth. Compare contact with the ideal pair."},
    {"Impact and machinery", "Gear train", "--train-lab", "DRIVE-05",
     "P starts three shafts. Inspect both contacts on the middle wheel."},

    {"Wind and power", "Peg drive", "--peg-lab", "DRIVE-06",
     "P runs the drive. Compare accumulated turns in the parallel shaft layouts."},
    {"Wind and power", "Crossed shafts", "--cross-lab", "DRIVE-07",
     "P powers a horizontal shaft. Observe the output on the vertical bearing."},
    {"Wind and power", "Pitched sails", "--sail-lab", "DRIVE-08",
     "P starts the wind. Compare output work as the boards enter shelter."},
    {"Wind and power", "Yaw and steering", "--yaw-lab", "DRIVE-09",
     "P runs the head. V looks down on the vane and wind direction."},
    {"Wind and power", "Windmill", "--mill-lab", "DRIVE-10,12,13",
     "P starts the mill. Follow wind power through the peg drive into the grindstone."},

    {"Hydraulic machines", "Water counterweight", "--lever-lab", "DRIVE-14   WATER-10",
     "0 then P releases the beam. Space connects the two vessels."},
    {"Hydraulic machines", "Sluice and winch", "--sluice-lab", "HYD-01,02",
     "2 then P lifts the blade with a weight. Compare the numbered trials."},
    {"Hydraulic machines", "Waterwheel", "--waterwheel-lab", "HYD-03..05",
     "P starts flow. Space closes the gate. Watch water still in flight."},
    {"Hydraulic machines", "Centrifugal governor", "--governor-lab", "HYD-06",
     "P starts the wheel. L disconnects the load. Watch the flow regulator."},
};
} // namespace clearing::ui
