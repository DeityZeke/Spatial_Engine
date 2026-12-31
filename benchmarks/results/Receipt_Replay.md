# A hot ore parcel and a packed oak receipt

31 December 2026 · [Headless replay](../../tests/receipt_replay.cpp) · [Mutable stock](Mutable_Stock.md) · [Oak stock](Oak_Stock.md)

## MAT-09 · Return to the survey

The crosshair at the ore landmark recovered the cubic metre at (0, 53, 54) from each saved Terrain world. The original GEO1 receipt identified 3,300 kg of copper ore at 12 °C. The trial promoted that exact assembly and supplied 2 MJ to the lower half-metre cube for one second. The local heat capacity was 288,750 J/K. Its temperature reached **18.9264 °C** while the seven other eighths remained at 12 °C.

An oak packet in the open socket blocked the attempted return. Once a second consumer took the packet, the host staged the standard Terrain return, verified the filled socket and switched its thermal sample from detached stock to the matching world coordinates. The site then held 29.72 MJ and detached ore stock was empty. A duplicate return failed. All eight temperatures survived a further restart after the wood transaction closed.

The headless host retains one promoted thermal owner. Its inventory replaces the original fixed-temperature accounting for this receipt. GEO1 owns the socket geometry and the cold material definition. A checked envelope pairs the unmodified Terrain save with a material checkpoint, the socket identity and the wood claim. The test regenerates the source receipt from the original survey to qualify the restored assembly. With the site filled and the consumer holding the packet, the envelope occupied 30,556 B for each captured survey.

## MAT-10 · Cross-owner refusal

A radius-12 scoop at the first front-facing trunk hit on oak placement 4 recovered about 749.94 g of shavings. The existing yard packed 375 g and retained the remainder loose. The packet carried 6,750 J of sensible heat. The retained trunk, loose shavings and one packet reconciled to the original volume, mass, capacity and energy. The replay used the following sequence.

1. The yard retained the immutable packet in escrow. The host granted its exclusive use to the survey. An obstacle query inside the socket hit the placed packet after 0.375 m.
2. A fresh yard store reloaded the damage and packet. The linked survey restored its holder and location. A second consumer took custody and the survey lost its physical placement.
3. The test rejected a stale survey claim, a wrong packet identity and an unpack outside yard custody. The yard also refused a full timber return while its packet remained outstanding. No file was written on refusal.
4. The filled ore socket refused the packet. The consumer released it to the yard once. Unpacking restored all shavings to the loose pool. Returning them restored the original trunk mass. A fresh store reloaded revision four with no packet and no loose stock. The former packet record could no longer qualify a survey restart.

## Scope and reproduction

This is a single-writer host trial. Only this host enforces the linked custody generation, socket occupancy and site temperature. The second consumer holds a claim and performs no combustion or material transformation. The ordinary yard and Terrain clients still lack a shared transaction service. The trial does not establish crash atomicity across files, unrestricted export, independent concurrent writers or hot returns using a standalone GEO1 record.

Build Release `receipt_replay_tests` with clearing enabled. CTest uses a generated seed 3701 survey. The additional run below passed on both 29,520 B captures with LLVM MinGW Release. Each run used a fresh temporary yard and removed its own file after verification.

```powershell
./build-wqwater/receipt_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
