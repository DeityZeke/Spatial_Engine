# M3d · Sliding and rolling on finite supports

27 December 2026, following a971969. [Contact solve](../../engine/simulation/motion/contact_islands.cpp) · [Local support](../../engine/simulation/motion/local_support.cpp) · [Fixture](../../examples/rolling_rig.hpp) · [Checks](../../tests/rolling.cpp) · [Replay](../../tests/impact_lab.cpp) · [Benchmark](../rolling.cpp) · [60 measured cases](2026-12-27-rolling.csv)

**Can a ball with friction outrun one that slides freely?** From rest the frictionless sphere travels 29.3 cm farther in one second. When both spheres get a push and topspin, friction converts some of the lower sphere’s spin into forward motion. It finishes 8.4 cm ahead even though sliding dissipates energy.

## Try the race

Open [Impact Lab](../../games/clearing/README.md#impact-lab) and press **9, P**. Use **K** three times to select topspin and **P** to release again. **E** changes the lower surface. The gold reference always has zero friction. Set both to Free to check that their positions agree. **J** stops at the first host tick where either centre has passed one metre.

Both 1 kg spheres have radius 110 mm, uniform inertia and identical initial conditions on finite grid slabs inclined 12°. The two isolated trials share one fixed placement snapshot and use separate contact populations. They advance together for one second. Positive slip is downhill contact-point motion relative to the track. Backspin starts at +10 rad/s and topspin at −19 rad/s around world Z. Each non-rest launch starts at 0.70 m/s. Colours, markers and fittings do not enter the solve.

| Launch | Free travel m | Slick travel m | Grip travel m | Grip slide steps / 240 | Grip end speed m/s | Grip endpoint sliding work J |
|---|---:|---:|---:|---:|---:|---:|
| Rest | 1.024 | 0.880 | 0.731 | 0 | 1.457 | 0 |
| Push | 1.724 | 1.580 | 1.239 | 19 | 1.957 | 0.082 |
| Backspin | 1.724 | 1.580 | 0.969 | 49 | 1.643 | 0.560 |
| Topspin | 1.724 | 1.782 | 1.808 | 26 | 2.554 | 0.223 |

For a solid sphere, rolling from rest requires a static coefficient of at least `(2/7) tan(12°)`, about 0.061. Grip (0.45 static, 0.32 kinetic) rolls at `(5/7) g sin(12°)` with no contact slip. Slick (0.04, 0.03) cannot sustain rolling on this slope. Its topspin launch passes through zero slip and starts sliding downhill. The free reference retains the initial spin. In these trials all centres remain within the plates. [Trial 8](Finite_Contact.md) still checks the much more rate-sensitive finite landing.

## Contact and conservation

The optional law uses a normal impulse and a two-dimensional tangential impulse per loaded contact. Project the latter to the impulse needed for no slip if it fits the static bound. Otherwise oppose slip at the kinetic bound. Existing skids begin at the kinetic bound. Iterate across the contact group until the normal and tangential constraints agree. Impulses between spheres act at one shared point. Across a small speculative gap, extend both lever arms in proportion to the radii. This preserves the pair’s angular impulse balance. Wall reactions include friction.

Measure endpoint sliding work from the final tangential velocity and the accepted impulse. It is part of contact loss. The remaining implicit-step defect includes both changes in linear and angular velocity. In all 60 cases, the absolute residual of initial kinetic energy plus gravity work less final kinetic energy, contact loss and integration defect stayed below 2.1 × 10⁻¹³ J. This checks accounting. The finite time step still affects travel and how much of a skid is assigned to each term.

[Tests](../../tests/rolling.cpp) check the analytical threshold and acceleration on a yawed incline, skid arrest, independent sphere impacts, edge and corner loads, wedge equilibrium and spin during free motion. A platform pose edit wakes the affected sphere. Removing the support preserves its angular momentum. A supported sphere spinning about its contact normal continues to rotate. A contact can have zero slip while its body is still moving.

## Cost and convergence

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20 Release, single thread. Run `cmake --build build --target rolling_bench` and `build\rolling_bench.exe` from the repository root. Each row in the CSV measures one moving sphere on the shared stand across twelve one-second runs following a warm-up. The standalone [Body3::onPlane](../../engine/simulation/motion/rigid_body.cpp) control splits an aligned skid at zero relative speed. It supplies a numerical comparison independent of finite support discovery. The table shows mean CPU milliseconds per simulated second across four free and eight friction-enabled cases respectively. Error and timing tails show the largest per-case values at each rate.

| Hz | Free ms/s | Friction ms/s | Position error mm | Speed error m/s | Spin error rad/s | p95 µs | p99 µs | Worst µs |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 60 | 0.097 | 0.118 | 17.00 | 0.00310 | 0.07039 | 2.2 | 3.5 | 10.7 |
| 120 | 0.224 | 0.226 | 8.50 | 0.00064 | 0.01454 | 3.0 | 3.4 | 25.1 |
| 240 | 0.387 | 0.446 | 4.25 | 0.00064 | 0.01454 | 2.9 | 3.4 | 105.2 |
| 480 | 0.771 | 0.888 | 2.12 | 0.00003 | 0.00058 | 1.9 | 2.5 | 23.5 |
| 960 | 1.544 | 1.777 | 1.06 | 0.00003 | 0.00058 | 1.9 | 2.0 | 9.5 |

The lab uses 240 Hz for this fixture. Maximum position error was under half a centimetre, or one tenth of a minor ruler interval. Doubling the rate halves the largest positional discrepancy. A single 105.2 µs outlier occurred in the 240 Hz free run. Timings include discovery, response and placement publication. Construction and one final full read are separate. The 1,184-byte local estimate counts tracked representation storage and excludes the shared fixed stand, allocator overhead and temporary work. Host staging, per-frame readout, rendering and file I/O are outside the measurement.

**Limits.** One coefficient pair per population, zero bounce, uniform spheres, fixed oriented boxes or grid boxes and straight trial drifts of at most half a radius. Touching tolerance under grip is 10⁻¹⁰ m. Slip classification uses 10⁻¹⁰ m/s. Failed convergence rejects the step. No rolling resistance, torsional friction, arbitrary solid tipping or general moving-material contact. Near-zero spin can remain active. A useful next comparison is an event split at skid reversal or support departure against these uniform rates.
