# Air measurements and mill comparisons

Open **F10** in Riverlands, select the section and choose a station. The [catalogue](air_drive_stations.inl) gives the numeric coordinates and keys. The [common controls](README.md) govern access, reset and saving. These [bounded recipes](air_drive_sites.cpp) use a four-second station clock for the air trials and fifteen seconds for the mills. Pause the world with P, arm with Space and use N for a single 60 Hz interval. One air interval spans three world steps.

## Air measurements

| Trial | What to try | What the instruments measure |
|---|---|---|
| 230 · AIR-01 | Let the box heat for a second. Press V to slide the intake shut. R reverses the wind. | Positive flow crosses the side inlet towards +X and the flue towards +Y. Burner temperature, oxygen and total suspended soot come from the field. The fixed timber panels include an insulated pocket for the slider. |
| 231 · AIR-02 | Run through the initial half-second charge, then watch the changing cell count. Repeat after V moves the flame. | An adaptive field runs beside a fixed half-metre grid. Arrival is the first step exceeding 0.000001 g/m³ at the original probe one metre above the initial burner. Zero means the threshold has yet to be crossed. The prepared count accumulates neighbour requests. The brief run allows partial recovery. |
| 232 · AIR-06 | Repeat the pulse with wind reversed or move the burner between steps. | Independent soot and carrier-aligned soot use the same forcing. Compare the partition sizes, suspended mass and one-metre transmission inferred from the concentration at a single fixed point above the initial burner. This is a local optical estimate. |
| 233 · AIR-07 | Use F to interrupt heating or V to relocate the burner. | A thermal refinement guard and the standard series policy both use series resistance. Read their respective carrier counts and stored energies. The carried, mixed and residual joules refer to the guarded branch alone. |
| 234 · AIR-18 | Step three times with no wind. Repeat from reset after pressing X once for a slit or twice for a solid screen. V and B independently enable heat and soot mixing. | A half-metre cell at the floor starts with 1 g of soot and a −60 J perturbation. The next cell across the face receives 8 mg and −0.24 J for the first unobstructed interval. The 1/64 m slot exposes one thirty-second of the face. A pressure solve around the screen adds transport to this mixing. Gross amounts include every mixed face. The transfer count describes carrier work. |
| 235 · STEP-08 | Toggle the opening with V while paused. Press C to reload one branch before the next air interval. Repeat with wind reversed. | Two burners start one air interval into their runs. C restores a checked pressure history against the geometry from its last solve. Both branches then use the new opening. Compare the signed X flux through the probe tile and the resulting differences in heat and oxygen deficit. |

These trials have finite box boundaries and prescribed wind. The 1.25 g/s wood charges use the existing fuel model. Shared station saves reconstruct models from accepted [input histories](Replay_stations.md). Station 235 additionally exercises the combustion owner's pressure checkpoint within that replay. It holds the prior and pending panel geometries separately.

## Mill comparisons

| Trial | What to try | What the instruments measure |
|---|---|---|
| 236 · DRIVE-12 | Run for two seconds. Use V to switch retained geometry off, then back on. G moves the support when clear. | Two identical mills execute the same standard integration intervals. Counts show detailed versus candidate searches, crossing reuse and pushes. Every step checks equality of accepted shaft angles, speeds and useful work. G moves a support assembly. The historical single-peg edit remains a separate control. |
| 237 · DRIVE-13 | V detaches or reshares the prepared profile. G moves just the second mill's support. Return the support to its original position before sharing again. | Two independently driven rigs initially share one qualified angular profile. Compare output angles, flights, constrained steps and fallbacks in the second rig. Movement invalidates that rig's profile. The donor keeps its own qualified limits. The displayed bytes belong to the donor profile alone. |

The mills begin with the same kit, controlled wind and fixed integration settings. Mechanical work on a translating support is outside these comparisons. The evidence covers short histories and selected operating conditions.

## Verification

Build `air_drive_sites_tests` and run `ctest --test-dir build -R "^air_drive_sites$" --output-on-failure`. The [headless checks](../../tests/air_drive_sites.cpp) cover each horizon, replay restoration, the pulse and slit calculations, pressure restoration across a pending panel change and mill comparisons. [Shared station tests](../../tests/shared_stations.cpp) exercise all advertised keys and authority delivery. These checks leave arbitrary long runs, cross-platform identity and performance under concurrent full load open.
