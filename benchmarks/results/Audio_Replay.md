# Stereo sources on a surveyed deck

[audio_replay.cpp](../../tests/audio_replay.cpp) exercises SND-01 to SND-04 with the Range cabin built once per experiment in each client style. The survey supplies a placement for a temporary level deck. Each archive must round-trip before and after the experiment. At x = -87, z = 640 m the basin ground is -8.01953 m, with solid below and air above. The highest of 126 sampled columns on the route gives a deck elevation of -3.77441 m. The test checks the fire, tap and listener locations against survey air and passes this translation into the cabin atmosphere step.

Windows Release, LLVM MinGW. The generated CTest ran both styles in 1.88 s. The separate archive run used the two paused survey saves.

```powershell
ctest --test-dir build-wqwater -R '^audio_replay$' --output-on-failure
./build-wqwater/audio_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

## Measurements

Each probe renders 12,000 stereo frames at 24 kHz from fresh, identically seeded generators. Values are RMS in signed PCM units, summed across ears unless separated. Source isolation suppresses unrelated sounds. A silent physical control skips audio synthesis.

* **SND-01** Lighting, extinguishing and relighting produced silence on the extinguished probe and 50.02 left, 184.47 right at the near-left station. Crossing to the right or turning around swapped the louder channel. The centre probe was balanced and quieter. Outside, the sum was 2.35. One second after relighting consumed 21,000 J. After one more step fuel and the full cabin archive matched the silent control exactly.
* **SND-02** With fire off and the door and window open, the exposed path measured 4.24 m/s and 420 RMS. The doorway measured 2.000 m/s and 113.85 RMS on grid, 1.998 and 113.80 on mesh. The sheltered corner measured 0.117 m/s and about 43.69 RMS on both. Reversing wind reversed the path and doorway stereo bias, keeping the same ranking. Sampling left both cabin archives unchanged.
* **SND-03** A finite rack heated dry iron to 160.01 °C after 218.68 s. A cold dose started the sizzle, followed by a quiet interval. Boiling began 7.917 s after pouring on grid and 7.900 s on mesh. The test requires 120 consecutive boiling steps at 100 °C and checks the rate-to-bubble response. The rolling boil gave 168.37 RMS. The complete pan and cabin records matched an independent silent evolution from immediately before the pour.
* **SND-04** Three successive 0.2 s draws produced the following local results. Cup input includes water subsequently evaporated. The measured reservoir loss must close against cup input and misses within 1e-12 kg. The check reconstructs impact gain and pan from listener and outlet positions, cup cross section, liquid mass and known support elevations. Switching only the wet flag on a control signal increases RMS for the wet response at each location.

| Receiver | Impact y (m) | Gain | Cup input (g) | Missed (g) |
|---|---:|---:|---:|---:|
| Cup under tap | 0.633822 | 1.20898 | 19.7218 | 0 |
| Board over cup | 0.828125 | 0.885903 | 0 | 19.6642 |
| Board removed, cup moved to yard | 0.625000 | 1.21938 | 0 | 19.6067 |

These are headless source and physical-state trials at sampled poses. The deck is a placement convention. Terrain does not own a saved cabin, affect local ventilation or propagate sound here. Cabin geometry controls airflow. Device playback, continuous listener movement, terrain occlusion, perceptual quality and multiple simultaneous streams remain outside this evidence.
