# Riverlands watermills

Use **F1** for the first mill and **F2** for the next. Open the gate with **X**. A delay separates gate discharge from the first arrival at the rotor. Watch the two tank quantities, the water in transit, speed and work. Toggle the independent load with **L** and the brake with **C**. **V** engages the rack drive and releases the independent load. The native clutch can refuse an engagement into a travel stop. Release the clutch before reapplying the load.

To use water at the [workshop](River_hearth.md), close the gate and let the race clear. Press **T** to collect 250 mL. Visit the cistern with **9**, then use **G** to deliver. Use the existing valve and cup to take water to the stove. The stored water and the exported amount remain distinct.

## Authoring workflow

The [CLI](../../tools/mill_author.cpp) and [Mill Studio](../../client/session/mill_studio.hpp) both use [MillPlan](river_mill_author.cpp). The supported assembly has two equal square vertical tanks, an aperture, a delayed race, a paddle rotor, a winch rack, a shaft load and a brake. The mechanical connection is typed and the bearings, paddles and channel use shared [geometry](river_mill_parts.cpp). Opening width, tank height, paddle count, rotor interception and gear ratio are fixed for this assembly.

The three operations below reproduce the shipped plan in a scratch file. Run the build command in a checkout already configured in `build-ii-mills`. The first authoring command replaces the output with a single-site draft. In the checked-in plan each operation targeted [game/content/riverlands.mills](../content/riverlands.mills).

```powershell
cmake --build build-ii-mills --target mill_author river_mill_tests waterwheel_tests -j 4
.\build-ii-mills\mill_author.exe --add 401 -480 -298 0 --tune 401 0.74 3 1.5 1600 200 9 120 120 --save build-ii-mills/demo.mills
.\build-ii-mills\mill_author.exe --read build-ii-mills/demo.mills --clone 401 402 -64 -362 90 --tune 402 0.91 6 2.25 2680 500 22 160 60 --save build-ii-mills/demo.mills
.\build-ii-mills\mill_author.exe --read build-ii-mills/demo.mills --clone 401 403 -460 -318 180 --tune 403 0.66 4.5 1.8 1860 220 17 136 90 --save build-ii-mills/demo.mills
```

Checkpoint `8974ae5` contains the implementation and site 401. Before that checkpoint a temporary pair was exercised in the build directory. After the checkpoint the second authoring command above ran against the one-site [game content](../content/riverlands.mills). Commit `85bd4d9` incremented the MILL1 record count and appended 402. The first row remained identical. The same solver, authoring tool and test executable handled both.

| Field | 401 | 402 | 403 |
|---|---:|---:|---:|
| Origin, m | −480, 89.625, −298 | −64, 60.625, −362 | −460, 86.25, −318 |
| Yaw | 0° | 90° | 180° |
| Paddle radius, m | 0.74 | 0.91 | 0.66 |
| Rotor inertia, kg m² | 3 | 6 | 4.5 |
| Area per tank, m² | 1.5 | 2.25 | 1.8 |
| Supply / receiver, kg | 1600 / 200 | 2680 / 500 | 1860 / 220 |
| Independent load / brake, Nm | 9 / 120 | 22 / 160 | 17 / 136 |
| Delay at 240 Hz | 120 intervals, 0.50 s | 60 intervals, 0.25 s | 90 intervals, 0.375 s |

`--tune` accepts the fields from radius through delay in table order. `--move ID X Z degrees` and `--clone ID newID X Z degrees` take an integer-metre position and a cardinal heading. `--remove ID` removes a definition. Use `--read` first and `--save` last. Omitting the output validates the proposed edits without changing a file. Studio edits a separate draft, supports **F7** save, **F8** reload and **F6** play or edit, and restarts its preview world after an accepted edit.

Programmatic authors call `MillPlan::place` to compute the support elevation before `insert` or `set`. Admission checks stable IDs, finite parameters, positive head, tank capacity, supported mechanics and placement against seed 3701. Studio **Insert** and CLI `--near ID newID` share `duplicateNear`. It tries four-metre lattice points in square rings from 16 to 48 m around the selected mill. A failed search leaves the plan unchanged. Use `--clone` for explicit coordinates. A new test world always starts from authored supplies.

The current application accepts up to eight mills. Keep centres over 20 m apart to separate interaction distances and over 160 m from the workshop because its projection remains exclusive. Foundation checks sample the GEO1 columns and relief at cell centres, require dry ground within the 1.5 m apron depth, reject existing excavations under the footprint and keep tree centres more than 10 m away. This is a placement policy for a fixed plinth. It does not solve terrain deformation or prove stability under arbitrary new constructions.

## Overlapping interest

The server publishes every mill whose origin lies within 80 m of the eye. The nearest supplies the HUD and command revision. Controls require a matching stable ID and revision, gaze towards the rotor and at most 9 m reach. Each other visible mill has separate transforms, water readings and occupancy. The client caches a local bounds hierarchy per visible ID. The GPU traverses each candidate against the current scene depth after a six-metre enclosing sphere check. Local shadows use the individual installation. Distant mills continue to advance under the same authority. See [C3h-II test records and screenshots](../../benchmarks/results/c3h-II/mills/README.md).

## Physical boundary

[RiverMill](river_mill.cpp) uses [Waterwheel](../../engine/simulation/water/waterwheel.cpp) with the [sluice and winch](../../engine/simulation/water/sluice.cpp). The 60 Hz host runs four 240 Hz transport intervals per active tick. Commands wake moving or flowing installations. A stationary wheel with a resting gate and empty race skips numerical advancement until another edit. Mechanical motion and obligations continue outside observer interest.

- Each installation starts with the two authored supplies at 12 °C and 1 kg/L. The hydraulic representation uses equal floor elevations and finite head. With the gate held open, discharge stops at equal levels. The rotor can coast afterward.
- The numerical gate reserves tailwater elevation as each packet departs. Physical basin volume comes from `tank(1)`, which excludes reserved packets. Mass is the two physical tank quantities plus the race plus cumulative exports across the installation boundary. A world-wide sum replaces those exports with the receiving owners. The 16 display segments indicate occupied portions of the race.
- Withdrawal uses whole 250 mL increments. It refuses a pending race because lowering tailwater would invalidate the recorded departure heads. The native operation removes sensible energy with the liquid and books the change in column potential as external work. The authority owns the flask, carrier and workshop delivery. A free gate can restart flow after a withdrawal.
- Load work includes useful resistance work and signed linked rack delivery. The shaft uses the rotor's angle. Switching the independent load changes resistance. Engaging the clutch connects the rotor to the gate train. The solver accounts for inelastic engagement and mechanical losses. It uses a reduced mean jet and torque model. There is no local fluid grid or dynamic paddle contact solve.
- RML1 stores the definition, active tick count, exported amount and native checked checkpoint including packets, clutch, gate, rotor and ledgers. Restore checks configuration, mass, sensible energy, elapsed time and the gate energy balance. The [authority](../../server/application/shared_world.cpp) validates site support, unique instances and external delivery records. A restored instance uses its recorded definition independently of changes to the local authoring file.

## Checks and cost

Run the following from the repository root after building the targets above.

```powershell
ctest --test-dir build-ii-mills -R '^(waterwheel|river_mill)$' --output-on-failure
.\build-ii-mills\river_mill_tests.exe --profile
```

Both tests passed on the shipped trio. The [owner tests](../../tests/river_mill.cpp) exercise HYD-01 through HYD-05 within the [historical inventory](../../docs/Capability_Inventory.md), including packet delay, brake response, linked rack movement, withdrawal and independent continuation after restoration. They check conservation against tank potential, shaft energy, manual work, losses and useful load. Each definition also ran 1,000 seeded command sequences with periodic restoration checks. Injecting a failed allocation during an active interval preserved the previous bytes. The separate flyweight governor remains a controlled trial.

| Held-open test | Active ticks to rest | Head released | Useful load | Checkpoint during transit / at rest |
|---|---:|---:|---:|---:|
| 401 | 578 | 3204.60 J | 207.10 J | 3452 / 572 bytes |
| 402 | 843 | 5180.12 J | 575.94 J | 2012 / 572 bytes |
| 403 | 669 | 3664.58 J | 454.27 J | 2732 / 572 bytes |

The [C3h profile CSV](../../benchmarks/results/c3h/mill_profile.csv) records timing distributions and ordinary allocation requests for mills 401 and 402 in a headless Release build on a Ryzen 7 7800X3D. Over 400 active steps after warm-up the single owner measured 1.1 µs median and the pair 2.1 µs median, 2.9 µs P99 and 4.4 µs maximum. The native transactional update copied its race once per active step. An additional staged copy doubled allocation requests for the single owner with identical final bytes. Idle measurements fell at the timer resolution with zero allocations. The figures exclude the host, terrain, transport, graphics and other active owners. Requested bytes measure allocator demand and say nothing about physical memory bandwidth.
