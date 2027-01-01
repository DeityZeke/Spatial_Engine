# M3a · Free rigid bodies and a first M3b sphere sweep

Historical baseline. [M3b and early M3s](Impact.md) supersede the rejection of simultaneous shared sphere impacts for frictionless groups and add a separate support experiment. The following describes the earlier revision.

27 December 2026 · following dced411 · [Interface](../../engine/simulation/motion/rigid_body.hpp) · [Implementation](../../engine/simulation/motion/rigid_body.cpp) · [Controls](../../tests/rigid_body.cpp) · [Harness](../rigid_body.cpp) · [Raw measurements](2026-12-27-m3a-rigid.csv)

**Two layouts with 500 identical impacts cost 0.199 and 0.399 ms per tick for 1,000 spheres.** A single-axis search worked well when the pairs were spread along the search axis. Moving the same pairs into separate lanes across Z increased candidate visits from 2,000 to 30,689,500 over two seconds. This is a headless numerical reference. Capacity for large connected contact groups remains unknown.

## Scope and ownership

The caller owns Body3 records, physical IDs, material references and boundary conditions. A pose is a centre of mass and a right-handed principal frame in metres. Bodies use constant homogeneous density, world velocity and spin angular momentum around their centre. Forces and couples remain fixed in world coordinates for one call. Each pair receives explicit experimental coefficients for restitution, static friction and sliding friction. A material database, deformable shapes, compound inertia and independently displaced centres of mass remain open.

- Full 3D translation under constant acceleration uses the ballistic integral. Sphere, box and solid cylinder moments derive from dimensions and mass. Orientation uses the existing Rigid basis. Split a constant applied torque around free rotation. Solve the midpoint Euler equation in the body frame and update orientation with the corresponding Cayley rotation. Retain angular momentum in the world frame. Spheres use ordinary axis-angle rotation. These approximations have finite phase error even when energy agrees.
- For a known common witness, strike applies the frictionless normal impulse that gives the requested coefficient of restitution. Both inverse masses and both angular responses enter the effective inverse mass. A force or impulse away from the centre can create spin. The host must provide valid geometry for this primitive.
- collideBalls solves the swept relative-distance quadratic under common gravity. An approaching sphere pair can exchange tangential impulse and spin. The impulse needed to remove slip is bounded by static friction, then kinetic friction for sliding. The inverse tangential mass contribution for each solid sphere is 3.5 / mass.
- onPlane solves the first descending root against an infinite fixed plane. Supported spheres can skid, change into rolling or roll down an incline. Resolve changing slip direction in slices of at most 1/240 s. Split a straight skid at zero slip. The support constraint cancels inward acceleration continuously. The stationary reaction can cover the entire call. Settling below 10⁻⁶ m/s normal speed within 10⁻¹² m of the surface under inward acceleration records removed normal kinetic energy separately as captureJ. Impact and sliding losses use lossJ. Neither receipt directly heats or damages anything.
- Flat boxes and cylinders can drop face-first and slide under a force through their centre. Their instantaneous plane impact is normal only. Friction during sustained support shifts the centre of pressure to balance its moment. If that point would leave the footprint the caller receives rejection. Tipping, arbitrarily oriented box contacts, edge or corner impact and general friction manifolds need another solver.

The reference accepts positive steps from 10⁻⁹ through 1 s. It rejects non-finite inputs, invalid frames or dimensions, excess event or rotation work and unsupported contact cases before committing the staged update. RBD1 serializes a body's identity, material, shape, frame, motion and accepted physical time with a checksum. The host must restore forces, laws, support geometry and membership separately. No hidden contact cache is required to resume.

## First collision discovery comparison

sweepBalls accepts a synchronized population with distinct IDs, common acceleration and one pair law. It sorts swept bounds by minimum X in the common falling frame, filters Y and Z, then evaluates exact relative sphere trajectories. At the earliest impact, advance the population and resolve disjoint simultaneous pairs. Rebuild bounds for the remaining interval so an earlier impulse can cause another encounter. Reject shared simultaneous witnesses and more than 256 passes atomically. The time grouping tolerance is 10⁻¹² s. Dense arrangements, near-ties and long chains are limitations. This baseline rebuilds and advances the **whole population** at every event. It has no retained spatial index, persistent contact islands, sleeping scheduler or joint solve.

## Controls

The [tests](../../tests/rigid_body.cpp) cover equal fall for 2 and 100 kg, torques around three rotated axes, a ten-second asymmetric tumble in two frames, and checkpoint continuation. Torque-free spin momentum is unchanged. The tumble checks absolute rotational energy drift below 10⁻¹⁰ J. The existing surface pressure sampler drives a falling 1 kg sheet to within 10⁻⁸ m/s of √(9.81 / 0.6) after five seconds under its specified quadratic load.

Equal and unequal head-on impacts at 1,000 m/s compare against the two-mass restitution formula. An oblique pair checks linear and angular momentum plus loss. An off-centre elastic box impulse checks the analytical effective mass. A drop from one metre above the plane checks first rebound height e² m for all three shapes. A 500 m/s sphere reaches and rebounds from a plane inside one step. Repeated bounces settle. Static hold, sliding, an unsupported tipping case, a skid ending at 5/7 of initial speed and rolling acceleration of 5/7 of tangential gravity are separate controls.

A 16-sphere line transfers momentum through 15 successive contacts in a single call, matching after input order reversal. Fifty independent simultaneous pairs succeed. Two simultaneous impacts sharing the same centre body reject without changing any input. These controls supplement the earlier [translation](../../engine/simulation/mechanics/block_motion.hpp) and [disc](../../engine/simulation/mechanics/traction.hpp) experiments.

## Choosing a sweep axis

[Matched rerun](2026-12-27-m3b-axis.csv) using the same hardware, fixtures and protocol below. Run rigid_body_bench --axes. The optional SweepAxis::adaptive mode chooses the largest population span divided by total projected swept width before each sort. It permutes temporary bounds only. Body IDs determine which body supplies the witness.

For 1,000 spheres across Z this reduced candidate visits from 30,689,500 to 60,500 and mean tick time from 417.38 to 189.40 µs. Across X the same 2,000 candidate visits cost 185.22 µs fixed and 189.81 µs adaptive. All four configurations recorded 500 hits, 875 J loss and the same final energy residual. Separate tests compare byte-identical body checkpoints for the Y and Z choices against fixed X. The original X control remains the default. Outliers and dense contacts can still defeat a single projection.

## Cost

Windows x64, Ryzen 7 7800X3D, LLVM MinGW clang++ with C++20, -O3 -DNDEBUG -static, linked to the existing Release spatial library. One serial thread. One excluded warmup sweep, then three repeats. Each run advances 120 ticks at 60 Hz. The table reports medians per statistic in **microseconds per population tick**, including staging, validation and publication. p95, p99 and maximum are for 1,000 bodies. Each repeat uses nearest-rank percentiles.

| Trial | 10 mean | 100 mean | 1,000 mean | p95 | p99 | Maximum |
|---|---:|---:|---:|---:|---:|---:|
| Known sphere pairs | 2.01 | 20.11 | 199.44 | 204.3 | 261.5 | 288.7 |
| Sweep across X | 2.23 | 26.35 | 199.26 | 243.1 | 256.3 | 309.5 |
| Sweep across Z | 2.13 | 28.37 | 398.83 | 434.5 | 593.6 | 1,153.9 |
| Freely tumbling boxes | 3.97 | 39.32 | 389.62 | 399.6 | 419.1 | 435.5 |
| Independent sphere drops | 6.30 | 62.06 | 618.26 | 1,198.9 | 1,214.3 | 4,140.6 |
| Already supported spheres | 2.85 | 28.06 | 281.54 | 287.6 | 305.1 | 357.8 |

Pair fixtures use 1 kg, 0.5 m radius spheres approaching at 2 m/s each, with 0.75 restitution and pair centres spaced by 20 m. The known pairs skip discovery. The two sweep trials use the same X search axis. Floating-point variation in collision time at larger X positions caused 123 sweep passes versus 121 along Z. All three controls produced 500 hits, 875 J loss and 1.5 m/s outgoing horizontal speeds at 1,000 bodies. The independent floor trial has 0.5 restitution and 0.5 / 0.3 friction, initial height one metre above contact and 2 m/s lateral speed. Its 23,000 repeated impacts included a synchronized settling spike. Stationary bodies still cost a scan and a support solve on each call. The largest absolute final energy discrepancy across the measured runs was below 7 × 10⁻¹⁰ J.

The CSV separates fixture creation, physics ticks, serialization and restoration. Serialized records reload and encode identically. For 1,000 X-distributed spheres the median serialized payload was 208,000 bytes, encoding took 780.1 µs and decoding 271.0 µs. body_B counts resident body vector capacity alone, 200,000 bytes for 1,000. Staging, sort scratch, temporary event lists, allocator overhead and records are additional memory. Timings exclude disk I/O, renderer and game interaction. The next useful controls are contact islands, coupled simultaneous normal impulses and a less axis-sensitive candidate index.

```powershell
cmake --build build --target rigid_body_tests rigid_body_bench
ctest --test-dir build -R rigid_body --output-on-failure
& build/rigid_body_bench.exe
```
