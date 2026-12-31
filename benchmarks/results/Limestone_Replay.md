# The limestone pools as a survey participant

**WATER-20 and WATER-22 · WQ7** · [Existing shape and hydraulic controls](Rock_Site.md) · [Restart test](../../tests/limestone_replay.cpp)

| Restored from Crown | Wedge replaced |
|---|---|
| ![Open V notch after loading the full survey](wq7/limestone.jpg) | ![The same sill repaired](wq7/limestone-return.jpg) |

In both desktop clients I paused Terrain, started the Crown spring and advanced it, entered **F6**, faced the lip with **2**, cut with **X**, let water run, paused those pools and used **F5**. Back at Crown I used **F5** again, returned to the specimen and replaced the wedge with **R**. Loading from Crown restored the flowing spring, notch and 650 kg of stock together. The paused 1920 × 1080 frames before replacement and after reload were byte-identical within each client. Loading the separate local slot from F6 also recovered the cut.

The first visit adds the 112-byte local record, four words of framing and the local pause flag within that framing. The generated control grew from 2,060 to 2,188 bytes. Earlier surveys retain their encoding until that visit. The new SRVC envelope holds a checked local record followed by the checked landscape record. Both must decode before replacement. Each site's clock retains its own pause control. The accelerated survey step advances a running specimen as well. The F6 camera is window state. There is no hydraulic connection to Crown.

Run `limestone_replay_tests` alone or pass two main Terrain saves made as above, with the cut pools paused and Crown wet. The two captured entries were each 29,668 bytes. The test restarts after 20 advances, reseals after another 40 and opens again 60 steps later. It checks the local bytes on each of 180 resumed ticks against continuous execution and compares full surveys at the end. For the ordinary and high downstream starts respectively the final tail held 717.905 and 3,263.47 kg. The initial flow changed sign. Independent probes check the occupied lip, triangle hits, 1 m and 0.5 m hydraulic sills, removed mass, volume, material energy and water inventories. A damaged pause flag or either damaged subrecord under a repaired outer checksum must leave the previous live survey intact.
