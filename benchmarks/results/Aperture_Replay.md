# Screened bore into the eastern pocket

31 December 2026 · [Headless replay](../../tests/aperture_replay.cpp) · [Cave geometry](Pocket_Replay.md) · [Capability register](../../docs/Capability_Inventory.md)

## GEO-04 · Open and reseal

The trial restores Terrain and enters the real main chamber. Seventeen crosshair excavations recover one cubic metre each at X 16 through 32, Y 53, Z 36. The resulting straight passage runs east into the sealed pocket. After the screen experiments the observer withdraws and returns every sandstone parcel through the client's stock command.

The measured region is X [15, 34), Y [52, 56), Z [35, 38) m. The original occupied volume was **204 m³**. Excavation reduced it to 187 m³. Returning the parcels restored all 204 m³. At each boundary the replay compares three views of the solid. It counts exact aligned grid units after subtracting the current socket from the original pieces, independently regenerates occupied fragments from the accepted geology and checks coverage against each of 228 metre-cell centres. Each return restores its socket to the grid reference.

Nine sight lines at the centre and one pitch inside the edges and corners check first-hit distances in both directions after every edit. The measured area remained zero until the seventeenth stroke, opened to 1 m² and closed on the first return. Both open and repaired survey records round-tripped. The unrelated eastern records remained unchanged.

## GEO-02 · Aperture and ventilation

Two temporary half-metre sliders share the pocket mouth at X 33 m. The trial checks that all three metre cells swept by the panels are open air. Each panel is one engine pitch thick, 1/1,024 m. The trial places the same local solid at two translated poses. It projects the actual translated corners into a rectangular scene for area and passage measurements.

The panels alternate outward by one pitch per edit. Each of 1,024 edits checks the measured area against the rail positions, the centre of the gap and the rate through the [air pressure solver](../../engine/simulation/air/pressure.cpp). Then 768 further single-pitch edits carry the left panel back across the opening until two disjoint slots remain. Their final widths are 0.25 m each.

| Clear area (m²) | Computed exchange (m³/s) |
|---:|---:|
| 0 | 0 |
| 0.0009765625 | 0.00121094 |
| 0.5 | 0.554545 |
| 1 | 0.876812 |

This is a local conductance test with an imposed pressure head per density of 2 m²/s², a 1 m² reference return and a discharge coefficient of 0.62. The independent series-orifice solution is 1.24 A / √(1 + A²) for area A in square metres. All rates agreed within 10⁻⁷ m³/s. The reference return is a test boundary. No second vent, longitudinal bore friction or sustained cave circulation is inferred.

## GEO-03 · Moving plume

The geology and both sliders occupy separate domains. Every placement reuses immutable local obstacle indices. The initial closed snapshot still blocked the centre ray after the sliders moved apart. The [plume solver](../../engine/simulation/air/aerosol.cpp) advanced one finite puff at 120 Hz on 65 sampled placements. The puff moved more than 0.1 m east. Its unobstructed density was positive at every probe.

An independent finite-segment slab test scanned every geological box and both translated panels at each of 105 targets per sample. Indexed visibility and sampled plume concentration agreed on all **4,825 clear and 2,000 blocked** paths per input. Withholding the last metre of the bore at half opening invalidated the aperture, passage list and ventilation measurement. The segment and plume queries also refused incomplete coverage.

## Reproduction and limits

Build Release `aperture_replay_tests` with clearing enabled. CTest runs a generated seed 3701 survey. The additional run used LLVM MinGW Release and both 29,520 B client captures. Each input produced the same results.

```powershell
./build-wqwater/aperture_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The bore is an actual client edit. The temporary shutter poses, pressure boundary and moving puff belong to this headless trial only. The visibility test uses direct paths. It does not simulate turbulent transport around a panel.
