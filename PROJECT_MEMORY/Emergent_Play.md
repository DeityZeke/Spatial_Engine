# Discoveries during play

Keep observations from ordinary play here, separate from milestones and acceptance criteria. Record what the player tried, what surprised them and what would be interesting to try again. Leave room for the behaviour to change as the simulation improves.

## 1 January 2027 · A second pair of hands

In [two-window play](../benchmarks/results/c3g/ui/README.md), the guest took the installed beam. The host could still see the bench but could no longer feed it. After replacement the host lifted and processed the same beam. Later the guest closed the flue. The host saw output fall to zero before the guest reopened it. Test the same shared intervention with a finite inlet and delayed discharge at a working wheel. The handcart still needs a more obvious location cue.

## Watching the pan heat

**Relayed in Nathan's shared review of bac4cfe, 2026-12-23.** Nathan noticed the bottom of the skillet glowing while other parts stayed dark. The review recorded his reaction as “this game is awesome”. The pleasure came from experimenting with the range and noticing where the heat seemed to go.

The base really does emit according to its temperature. The sides and grip were decorative and had no independent thermal state. That distinction matters when revisiting the observation. Try moving the pan between plates and adding cold water. Once the sides and handle have thermal owners, look for a delay as heat travels into them and compare which surfaces cool first.

## Copper between stones

**Reported by Nathan, 2026-12-23, after 6792aca.** A heated stone brought the copper plate up to temperature. Sandwiching the plate between two cold stones kept it cool for a while. Adding a cool stone above copper already warming on a hot stone seemed to accelerate warming briefly, then slow it. A single stone on the centre pad passed 50 °C.

The old fixed 12 °C bath and 14 W/K loss predict an isolated steady temperature of about 441 °C at a constant 6 kW. Actual oxygen limitation can reduce it. In a [matched replay](../tests/clearing.cpp) with that bath, copper kept warming in both branches. The covered plate warmed slightly more slowly from the first step. The original starting temperatures and timing are unknown. A rising temperature and an increasing warming rate are different observations.

**Nathan's clarified sequence.** In **M**, move copper 3 → 2, Stone C 1 → 3, copper 2 → 3 and Stone B 1 → 3. Copper can cool between the two stones while Stone A heats alone on 1 → 2. At about 60 °C turn off the fire, move B 3 → 1 and copper 3 → 2. Watch it warm. Save with **F5** before adding C 3 → 2. Compare with an uncovered run using **F9**.

**Follow-up replay.** Rebuilt 6792aca and compared with de5328e. Tried 0, 2 and 10 s of initial copper heating and waits of 1, 5, 10 and 30 s before covering it. The de5328e run used two wood portions. In both host styles the cooler cap reduced copper's initial warming rate and the covered rate stayed below the uncovered one over the next 600 steps. The exact player timings remain unknown.

In the 2 s preheat, 5 s wait grid example, the original copper cooled from 14.27 to 13.25 °C in slot 3. At the final placement its warming rate went from +0.163 to +0.156 °C/s. In de5328e it went from +0.176 to +0.169 °C/s. Sampling the rounded temperature every 0.2 s gave jumps of 0.03–0.04 °C while the rate fell. That interval illustrates a possible reading effect. The simulation runs at 60 Hz. The live contact watts can rise because they sum both transfers, including heat leaving copper for the top stone.

**After adding exposed-area exchange.** In the clarified sequence with two seconds of copper preheating and five seconds on the hot stone, putting on the cold stone still slowed warming. The surrounding air was warmer than the plate, so covering it reduced incoming heat. In a second trial we prewarmed the upper stone to 18.28 °C and put it on 19.34 °C copper. The copper lost about 62 W less to the cooler air and gave about 21 W to the stone. Its warming rate increased from 0.115 to 0.123 °C/s. This establishes a related effect under the new model. The original observation remains uncertain.

[Try both cooling rules](../games/clearing/README.md#compare-copper-cooling) on the same frozen state. The launcher replays ordinary inputs. No special heating behaviour is attached to a sandwich.

## Smoke signals from the cabin

**Reported by Nathan, 2026-12-23.** With smoke already built up indoors, Nathan experimented with the chimney damper and window. Varying the air supply and the amount of stored smoke changed how dense and dark the plume looked. Timing the damper produced visible gaps. He could make a rhythm of darker puffs and clear intervals, and kept playing just to see how much control he had.

The interesting discovery was that **the room could store smoke for later release**. A player could use that delay to make a visible pattern without a signalling command. Whether another player could read it from a distant hillside is an open question.

**To revisit after changes to smoke or ventilation**, watch the chimney from outside in the [woodland clearing](../games/clearing/README.md#try-the-cabin). Light the fire with **F**, close the flue with **C** and let smoke accumulate. Open and close the flue in short bursts. Try the same rhythm with a different window opening using **[** and **]**, then with less smoke in the room. Can you still influence the contrast and spacing of the puffs? Watch what happens to smoke already in the air between releases.

This is a suggested way to explore the observation. The original timing, wind and game variant were not recorded. A future plume can look quite different and still give the player that control.
