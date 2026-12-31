# Can the fireplace still send a signal?

31 December 2026 · FIRE-01 to FIRE-05 · [Test](../../tests/smoke_replay.cpp) · [Player observation](../../PROJECT_MEMORY/Emergent_Play.md)

**Yes, the gaps survive in the simulated cloud history.** After 31 s with the flue shut, open it, shut it and open it again for 1.5 s each. With both batches still aloft, the test checks for old and new chimney parcels and rejects any aged between 1.75 and 2.75 s. This checks the physical source of the effect. It does not measure how far away a player can see a signal.

| Client input | Flue pulses in tracer units | Door before / after reversal, m³/s | Window before / after, m³/s | Tracer returned over next 3 s |
|---|---|---|---|---:|
| Microvoxel | 0.102681, 0, 0.104200 | +4.181 / −4.146 | −4.354 / +4.310 | 0.056167 |
| Traditional | 0.102693, 0, 0.104217 | +4.163 / −4.128 | −4.337 / +4.293 | 0.055257 |

After the pulses the flue closes and both wall apertures open. Positive is inward. Summing all bands separately for each direction includes the make-up inlet. Air balance closes within 10⁻⁸ m³/s. The test accounts for interior smoke, released parcels, recapture and dispersion to within 10⁻⁸ tracer units.

The integrated 60 Hz hearth run and its 120 Hz control agreed within 0.000198 in one-metre transmission, 0.00000016 in oxygen fraction and 0.0013 °C at the two sample heights. The 60 Hz dose was about 0.677 standing versus 0.191 crouching. The actual cabin bytes at the end of the sealed interval and after reversal matched a passive-observer-free run. The measured oxygen consumption per kg of fuel matched the configured heat yield divided by energy per kg of oxygen. This is a model consistency check.

The separate long run deliberately uses the calibrated, continuously supplied reference fire at 10 Hz with its flue and both wall openings closed. After 3,600 s it produced 42.68% power at a measured 16.04% oxygen fraction. Opening the wall apertures restored full power within 30 s at 60 Hz. A normal starting charge would run out first.

The [WQ7](WQ7.md) survey supplies a checked dry anchor at X −87, Z 640 m. Both cabins run through translated shelter steps on their respective geometry providers. The temporary cabin checkpoints are independent of the unchanged survey. The comparison uses the existing layered solver and does not establish a full atmospheric field or render a new fireplace in Terrain.

Build and run `smoke_replay_tests` without arguments or with the [two saved survey paths](WQ7_Replay.md).
