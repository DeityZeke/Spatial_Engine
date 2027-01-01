# C3h installation and authoring checks

1 January 2027 · Windows x64 · 0.1.3:0 · [Implementation report](../../../docs/Consolidation_Report.md) · [Play](../../../docs/Shared_Riverlands.md#watermills) · [Studio and graphical evidence](ui/README.md) · [Mesh conversion](voxel/README.md)

## Physical accounting

The [native test](../../../tests/river_mill.cpp) checks mass and energy against the initial columns and externally supplied work, independently computes equal-depth equilibrium and head, and compares continuation after restoration. The [raw records](ledger.txt) include both sites. The last row below is a separate run from the initial state with the gate held open.

| Mill 401 | Upstream kg | In transit kg | Receiver kg | Cumulative export kg | Rotor J | Released head J | Load work J | Wheel and train losses J |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Initial | 1600 | 0 | 200 | 0 | 0 | 0 | 0 | 0 |
| Tick 105 | 1393.104 | 68.827 | 338.069 | 0 | 38.082 | 1614.390 | 44.855 | 1061.642 |
| Closed, drained, two withdrawals at tick 195 | 1357.635 | 0 | 441.365 | 1 | 8.437 | 1834.931 | 100.940 | 1736.576 |
| Held open to rest at tick 578 | 900 | 0 | 900 | 0 | 0 | 3204.600 | 207.099 | 3002.591 |

At tick 105 the initial 8560.860 J plus 60 J external work equals 6946.470 J in gate and columns, 474.901 J in transit, 38.082 J in rotation, 54.910 J gate losses, 1061.642 J wheel and train losses and 44.855 J useful work, rounded. Released head is a cumulative transfer and already feeds this balance. The stop impact includes energy supplied to lift the gate. No overflow path is used. Mill 402 settled at 1590 kg per column after 843 active ticks and delivered 575.939 J.

The native withdrawal control takes 0.25 and 0.75 kg. [Ordinary play](ui/README.md) moves 0.25 kg per filled flask and checks the cistern change from 4 to 4.25 kg. A pending race prevents withdrawal. Failed or interrupted deliveries retain the flask. A [two-player test](../../../tests/mill_session.cpp) checks nine transfers, observation independence, conflicts, disconnects and rejection of a checksum-valid load missing its flask without replacing the active generation. Its heated checkpoint held 0.213375 kg in the pan and the two loads had received 57.4681 and 131.14 J. Carrying has no simulated mechanical cost.

The [workshop run](rack.txt) registered a second burning beam after 548,186 ticks with 4.500008735 kg consumed across both beams. The [site control](../../../tests/river_workshop.cpp) checks source claims and restart. [Separate range endurance](endurance.txt) exhausted 4.5 kg with a dry pan and with a 0.25 kg water charge. The independent installation and range runs do not establish unlimited combined endurance.

## Cost and remaining latency

The [Release session run](forged-test.txt) measures a local authority step, including publication and application to an existing client every third step. Each row is a different interval of the run. The open gates may settle. All times below are microseconds.

| Workload | Steps | Median | P95 | P99 | Maximum |
|---|---:|---:|---:|---:|---:|
| Held | 360 | 0.2 | 0.9 | 1.1 | 1.5 |
| One active | 360 | 1.3 | 2.4 | 2.6 | 3.9 |
| Two open gates | 360 | 2.2 | 3.6 | 3.7 | 3.9 |
| Tap and mill | 240 | 8.5 | 13.0 | 15.2 | 16.4 |
| Open gates, range and tap | 120 | 29.4 | 44.2 | 73.7 | 74.7 |

For the last interval, 40 publications had a median of 2.5 µs and 40 applications a median of 0.7 µs. The [native profile](mill_profile.csv) counted zero requests for the held pair and 800 allocation requests for 1,728,000 bytes over 400 active pair updates. An extra copy doubled the single owner's requests. See the [physical assumptions and measurement boundaries](../../../game/gameplay/River_mill.md#checks-and-cost).

The [earlier run](baseline.txt) measured one reload at 922.859 ms including 544.628 ms constructing the forest and 368.518 ms rebuilding terrain. The later run reused the matching immutable forest and took 293.540 ms. Read took 3.259 ms, envelope and mill validation 0.383 ms, terrain 284.872 ms, forest 0.0006 ms, installed owners 4.770 ms and publication preparation 0.247 ms. Applying to an existing player took 1.7 µs. Saving measured 3.190 ms versus 2.071 ms earlier. These are single samples with different terrain timings. Terrain remains synchronous. Cold loads still need construction.

The [1080p camera sweeps](ui/README.md#frame-study) measured median GPU compute of 7.84 ms stopped and 8.00 ms working, median frame interval 17.06 ms in both and peak working set 219,279,360 bytes working. The CPU rows exclude network transport, display, scheduling and cold client setup. No tail guarantee follows from these samples.

## Verification boundary

[13 focused Release suites](ctest.txt) cover engine controls, application and shared state, TCP, pacing and conversion. [Four Debug suites](debug.txt) exercised the native wheel, installed mill, shared session with mills and mesh conversion. [Desktop checks](ui/README.md) used scripted inputs and visual review in both profiles. A [dedicated traditional-profile repeat](packaged.txt) ran against a copy of the deployed build. [Seven imports](voxel/README.md) produced identical occupancy for the same fixture. These checks leave the broader qualification matrix open.
