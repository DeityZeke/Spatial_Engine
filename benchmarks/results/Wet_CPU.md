# Wet chamber · Finite water through an edited wall

29 December 2026 · [Benchmark](../chamber_water.cpp) · [Live geometry](../../examples/chamber_water.cpp) · [Discharge](../../engine/simulation/water/space_flow.cpp) · [Dry chamber control](Space_CPU.md)

**The ratio of wet areas alone underestimates the flow ratio.** At a room depth of 1.25 m with an empty shaft, the rectangular opening has four times the wet area of the wedge and transfers **five times** as much water per second initially. The extra area lies low in the opening, where the pressure head is greater. Closing a lower opening can even reverse flow through the remaining upper one.

## Boundary qualification

The [existing chamber](../../examples/chamber.hpp) has a 4 m² floor and a 2 m ceiling. Its shaft has a 0.25 m² floor. Depths here start at Y = −9.5625 m. The modeled shaft ends 2.25 m above this floor, giving 562.5 L of shaft capacity before any wall cut. Both pools are vented at the same prescribed pressure. The shaft has a finite ceiling on modeled storage and no exterior discharge. No gas, wave, jet or momentum dynamics are advanced.

The [guard measurement](wet/cpu-guard.csv) rejected an earlier 2.5 m shaft height. The surrounding 62.5 mm collar contained **0.454884 L** of additional free space in its bounds. Even at 2.4375 m it enclosed 0.006202 L extra. The whole-box certificate cannot distinguish an unrelated void from a possible escape route by volume alone. At 2.375 m and below in this sweep, the excess vanished. The chosen 2.25 m height keeps a margin above the chamber ceiling and excludes the ambiguous support. This qualification covers a bounded pair with protected surroundings.

## One simulated hour per configuration

[Flow trace](wet/cpu-flow.csv) · Fifteen independent runs of 216,000 updates at 60 Hz. Each begins with the listed room and shaft masses drawn from a 9,000 kg inventory at 18 °C. The remainder stays in the reserve. At 1,000 kg/m³ each kg corresponds to one litre. Positive discharge enters the shaft. All paired columns give room first, then shaft. Wet area and rate are initial values at the higher surface.

| Opening or control | Start (kg) | Start depth (m) | Wet area (m²) | L/s | End (kg) | End depth (m) |
|---|---:|---:|---:|---:|---:|---:|
| Sealed | 5000 / 0 | 1.250 / 0 | 0 | 0 | 5000 / 0 | 1.250 / 0 |
| Wedge below sill | 3500 / 0 | 0.875 / 0 | 0 | 0 | 3500 / 0 | 0.875 / 0 |
| Wedge at sill | 4000 / 0 | 1.000 / 0 | 0 | 0 | 4000 / 0 | 1.000 / 0 |
| Wedge just above | 4100 / 0 | 1.02498 / 0 | 0.000312 | 0.05009 | 4041.748 / 58.252 | 1.010434 / 0.233007 |
| Box just above | 4100 / 0 | 1.02424 / 0 | 0.012121 | 2.396 | 4000.051 / 99.949 | 1.000012 / 0.399795 |
| Wedge at fixed depth | 5007.8125 / 0 | 1.250 / 0 | 0.03125 | 15.872 | 4709.800 / 298.012 | 1.176477 / 1.176477 |
| Box at fixed depth | 5031.25 / 0 | 1.250 / 0 | 0.125 | 79.361 | 4716.146 / 315.104 | 1.173611 / 1.173611 |
| Wedge at fixed mass | 5000 / 0 | 1.248077 / 0 | 0.030771 | 15.569 | 4702.517 / 297.483 | 1.174676 / 1.174676 |
| Box at fixed mass | 5000 / 0 | 1.242424 / 0 | 0.121212 | 75.781 | 4687.500 / 312.500 | 1.166667 / 1.166667 |
| Upper wedge only | 2000 / 0 | 0.500 / 0 | 0 | 0 | 2000 / 0 | 0.500 / 0 |
| Wedge and lower box | 2000 / 0 | 0.492424 / 0 | 0.121212 | 75.781 | 1859.375 / 140.625 | 0.458333 / 0.458333 |
| Wedge and lower box | 5000 / 0 | 1.232683 / 0 | 0.277071 | 418.825 | 4648.390 / 351.610 | 1.145808 / 1.145808 |
| Wedge with backwater | 5000 / 300 | 1.248077 / 1.183216 | 0.030771 | 12.529 | 4981.692 / 318.308 | 1.243569 / 1.243569 |
| Wedge from shaft | 0 / 450 | 0 / 1.675 | 0.125 | −137.142 | 199.491 / 250.509 | 0.049873 / 1.002033 |
| Box from shaft | 0 / 450 | 0 / 1.550 | 0.250 | −251.867 | 199.99996 / 250.00004 | 0.050000 / 1.0000001 |

The two 4,100 kg controls and both reverse pours were still draining at one hour. The expected limiting inventories are 4,000 / 100 kg and 200 / 250 kg respectively. In the wedge trickle just 58.252 kg had passed and the remaining rate was 0.005648 L/s. The box had passed 99.949 kg. The model does not resolve viscosity, wetting or surface tension near a vanishingly small head. The remaining runs reached rest. The precharged shaft accepted just 18.308 kg versus 297.483 kg with a dry shaft.

### Independent controls

- Each side owns 0.25 m of channel length up to the wall midpoint. At depth d, let A(d) be the sum of wetted aperture areas. For this extruded fixture the expected volumes are 4d + 0.25A(d) and 0.25d + 0.25A(d) in m³. For the upper wedge use h²/2 and for the rectangular opening use h/2, with h clamped to 0–0.5 m above the relevant sill. Sills are 1 m and 0.25 m. This calculation checks the capacities derived from polygons and the level inversion.
- The analytical control integrates the local width times the square root of the pressure head, using the primitive of each linear width segment. The driving head at height z is max(0, higher stage − max(z, lower stage)). Multiply the integral by 0.43√(2 × 9.81) and apply the direction. At a dry receiver with h ≤ 0.5 m the integrals are 4h^(5/2)/15 for the wedge and h^(3/2)/3 for the box. The engine instead evaluates weighted endpoint widths of the actual polygon bands. These checks test agreement within this reduced model. The coefficient has no field calibration.
- At 0, 1, 10, 60, 600 and 3,600 s the measured rates agreed with the primitive within 1e−10 m³/s, and masses reconstructed from levels agreed within 1e−8 kg. At every tick the donor approached its independently computed limit without moving away by more than 1e−9 kg. This limit uses a common depth when both sides can reach the sill, otherwise the donor retains its sill inventory. The sealed pair retains its initial masses.
- Across all ticks the largest total residual was **1.13e−10 kg** and **9.42e−6 J** against 9,000 kg and 677,160,000 J including the reserve. These are liquid mass and sensible heat. Hydraulic head losses are dissipative. There is no mechanical energy or momentum balance claim.

## Closing a wet wall

[Edit trace](wet/cpu-edits.csv) · Start sealed at 5,000 / 300 kg. Apply each change after ten seconds of advancement from the preceding edit. Each edit leaves the exact two masses and sensible energies in their original owners. Occupied water in a restored section raises the local surface on that side. The independent check uses the missing wet aperture at each old level times the corresponding 0.25 m channel length.

| Change | Sand held (kg) | Water displaced (L) | Initial flow (L/s) | Room / shaft 10 s later (kg) |
|---|---:|---:|---:|---:|
| Upper wedge | 103.125 | 0 | 12.529 | 4981.692 / 318.308 |
| Square upper cut | 206.250 | 0 | 49.365 | 4962.500 / 337.500 |
| Open lower box | 412.500 | 0 | 247.504 | 4910.417 / 389.583 |
| Close lower box | 206.250 | 125.000 | −119.259 | 4962.500 / 337.500 |
| Restore upper incline | 103.125 | 44.722 | −19.423 | 4981.692 / 318.308 |
| Seal | 0 | 14.831 | 0 | 4981.692 / 318.308 |

Closing the lower box lifts the narrower shaft to 1.3722 m and the room to 1.2207 m. The shaft then drives water back through the upper opening. The final seal leaves separate depths of 1.2454 and 1.2732 m with no further exchange. Cumulative crossing totals reached 89.583 kg forward and 71.275 kg reverse. Reconstruction is an externally prescribed lab intervention. Its work is outside the heat ledger.

After reopening the wedge and charging the room to 8,020 kg, restoring the wall would exceed the room's 8,000 kg capacity. The rejected operation left the district and water checkpoints byte-identical.

## Work and storage

[Timing samples](wet/cpu-perf.csv) · Windows 10 Pro 19045, Ryzen 7 7800X3D, 32 GiB, LLVM MinGW Clang 23.1.8 C++20 Release. One CPU thread. Reported time is the median of 13 batches after one warm-up, divided by the batch size. Setup and CSV output are outside the timed interval. Heap requests and peak additional live bytes cover each whole batch. Local accounting adds overhead to ordinary C++ new and new[] calls and excludes allocator overhead, aligned allocation, direct malloc, stack and runtime caches.

| Operation | Calls/batch | µs/call | Requests | Peak added B | Result B |
|---|---:|---:|---:|---:|---:|
| Dig chamber on pristine site | 1 | 1259.6 | 10537 | 1345164 | 20784 |
| Prepare owner on wedge | 1 | 1793.4 | 22598 | 428472 | 664 |
| Advance with retained geometry | 60 | 0.150 | 0 | 0 | 552 |
| Requalify every tick and advance | 60 | 1671.267 | 1355880 | 428584 | 664 |
| Resting advance | 16384 | 0.00147 | 0 | 0 | 552 |
| Save water | 512 | 0.439 | 4096 | 192 | 104 |
| Restore water | 1 | 1686.9 | 22598 | 428472 | 664 |
| Save pair | 32 | 2.809 | 992 | 1664 | 832 |
| Restore pair | 1 | 24407 | 23456 | 3407144 | 664 |
| Cut wedge | 1 | 406.6 | 1698 | 1261356 | 664 |
| Enlarge wedge to box | 1 | 277.6 | 1569 | 1259876 | 664 |
| Add lower box to wedge | 1 | 229.7 | 2581 | 1283068 | 1208 |
| Seal wedge | 1 | 91.0 | 1016 | 1238852 | 296 |
| Reject overfull seal | 1 | 89.2 | 1016 | 1238852 | 552 |

The first 60 active ticks of the 5,000 / 0 kg wedge run transferred the exact same cumulative mass with retained and freshly requalified geometry. The expensive control repeats full boundary qualification on an unchanged site. Its purpose is to expose avoidable work. The resting path only handles tick bookkeeping. These figures cover a single isolated pair, excluding rendering, host scheduling and I/O.

Result bytes count the liquid owner plus allocated capacities of its curves and aperture bands. A copied owner trims vector slack, hence 552 B for steady updates versus 664 B after preparation. The dig row reports the site's cut storage. The save rows give serialized bytes, with 728 B district and 104 B water in the pair, excluding any outer client envelope. Pair restoration reconstructs both charts in reverse admission order and binds water to the reconstructed geometry. Staging the site during an edit costs around 1.24–1.28 MB of transient storage even for the rejected seal. Large-world edit and load costs remain open.

## Reproduction

Use the configured Release build from the repository root. Each invocation validates its own workload and writes CSV to standard output.

```powershell
cmake --build build-engine --target chamber_water_bench
.\build-engine\chamber_water_bench.exe | Set-Content -Encoding ascii build-engine/flow.csv
.\build-engine\chamber_water_bench.exe --edits | Set-Content -Encoding ascii build-engine/edits.csv
.\build-engine\chamber_water_bench.exe --guard | Set-Content -Encoding ascii build-engine/guard.csv
.\build-engine\chamber_water_bench.exe --perf | Set-Content -Encoding ascii build-engine/perf.csv
```

