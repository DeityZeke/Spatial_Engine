# A charged hearth at the Crown sites

[Heat replay](../../tests/heat_replay.cpp) exercised HEAT-01 through HEAT-05
on Windows x64 in Release. The CTest run generated a wild seed 3701 survey.
The explicit second command also restored both 29,520-byte Terrain archives.

```powershell
ctest --test-dir build-wqland -R '^heat_replay$' --output-on-failure
.\build-wqland\heat_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

All three runs passed. The trial reads the live column heights at x = −87
and −67 m, z = 640 m. It requires solid below and air above both anchors,
uses the first for Clearing shelter transport and cabin persistence, and
sizes the heating line from their three-dimensional separation. The cabin
and line are temporary. Only Terrain comes from the archives, and the test
requires its checkpoint to remain byte-identical. No foundations, terrain
heat propagation or new gameplay controls were tested.

## Charge, stack and removal

For HEAT-03 through HEAT-05 the cabin burns 399,000 J over 19 s at 60 Hz.
After 4 s the copper leaves the pad for the shelf. A stone takes its place
for 15 s. With the fire extinguished and fuel remaining, the test stacks
the copper and a colder stone on that base and round-trips the cabin.
It then lifts the cap onto an empty ledge and returns the copper to the
shelf. These moves take no simulation time, so area changes can be
compared at fixed temperatures.

| Measured quantity | Generated and grid | Mesh |
|---|---:|---:|
| Base to copper, W | 169.33544 | 169.33532 |
| Cap to copper, W | −94.81566 | −94.81578 |
| Cooling between stones, 0.01953125 m², W | 7.32623 | 7.32420 |
| Cooling after lifting cap, 0.1171875 m², W | 43.95736 | 43.94520 |
| Cooling on open shelf, 0.21484375 m², W | 80.58848 | 80.56619 |
| Four solids' loss over next 10 s, J | 2,277.216 | 2,275.973 |
| Air and lining change, J | −61,303.546 | −61,155.650 |
| Declared exports, J | 63,580.762 | 63,431.623 |
| Warm-air control, signed transfer to air in one tick, J | −19.00006 | −18.99999 |

Contact power uses the sum of the two half-thickness resistances and
the actual temperature difference. The cap contribution vanishes first,
then the base contribution. Independent one-step copies disable secondary
radiation to isolate each contact from the adjacent stone's energy change
after convection. The test also checks the copper's net change, absolute
throughput and exposed-area film loss. The main run retains radiation.
It reconstructs stored energy each tick from dimensions, densities,
specific heats, layer volumes and temperatures. Fuel debit, solid
exchange and air plus lining close within 0.00001 J including signed
exports. A 35 °C air control reverses the exchange after shutdown.

## Separate thermal controls

HEAT-01 replays the 101,960.567 J supplied to **all** solids during the
stone heating interval as a concentrated corner dose on a grid or mesh
copy of the base at its world pose. This is a separate source prescription.
The opposite corner stays at 12 °C initially. The hot field rejects merging
at 0.01 K tolerance. After 120 cooling steps of 0.1 s, the measured spread
is 0.000760 K and 16 regions merge into one. Stored energy matches the
dose times 0.9 raised to 120 before and after merging. A retained hot copy,
the geometry snapshot, journal checks and 256 ray and temperature samples
per audit check independence of occupancy and heat.

HEAT-02 replays the ten-second solid loss as one pulse on a fixed
nine-store line with equal capacities. The last store represents the
idle cabin's 69 m³ lower layer. A separate edge sum drives that layer's
air update with no wall losses or ventilation. Its first gain occurs
eight steps after injection. Every store matches a full sweep exactly
and the independent edge sum within 0.0000001 J for all 160 steps.
The active schedule skips 128 of 2,560 directed neighbour visits.
A rejected zero-budget update preserves the pending count and last
change list, and retry agrees with both controls. Final air warming
is 0.003004 K for grid and 0.003003 K for mesh. This checks wake on
arrival over an existing connection. Dynamic pipe attachment and
simultaneous energy routing between the two cabins remain untested.
