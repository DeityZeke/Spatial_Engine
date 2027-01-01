# Riverlands workshop desktop checks

On 1 January 2027, [Workshop.ps1](../../../../tests/Workshop.ps1) sent Win32 keyboard events to the Windows Release game, waited for command receipts and captured F12 frames. The game used Vulkan FIFO on a GeForce RTX 4070 Ti SUPER. Each run used fresh save and capture directories. The images here are 960 × 540 reductions of 1920 × 1080 frames. These were automated desktop checks with visual inspection. They did not assess audio.

## Play the route

Open **F10 → Riverlands → Workshop and sawbench** or press **5** in the shared world. Number keys return you to the relevant work positions. Wait for each command result before issuing the next one.

1. At **1**, dig with **X** and take that parcel with **Y**. Press **7**, then **Y** to set it on the west footing. Repeat at **1** and **8** for the east footing. The hillside supplied soil in these runs.
2. At **2**, press **C** four times. Wait for the log to settle, then press **2** again and **G** to [recover a beam](gathered.png). Use **5** then **V** to [span the two piers](beam.png). The game refuses to remove a loaded pier.
3. Press **V** to lift the beam and **J** to deliver it to the sawbench. Each successive **J** saws a billet, splits it, takes a quarter or loads the range. The first loaded quarter supplied 6.30 MJ.
4. At **6**, compare the [cold range](cold.png) with the [fire after pressing I](fire.png). Close the flue with **K**, then reopen it. **M** moves the sash and **O** moves the door. Use **5** to [look through the open doorway](open.png).
5. At **9**, move the cup under the tap with **T**. Open the valve with **Z** and [watch the cup fill](running.png). Close the valve with **Z**, return the cup with **T**, then use **6** and **F** to pour it into the pan. **U** adds a separate measured dose.
6. Leave with **3** and return with **6**. The host can pause with **P**, save with **F5**, extinguish the range, close the door and restore the earlier state with **F9**. Press **6** again to inspect the [restored range](restored.png).

## Results

| Run | Observations |
|---|---|
| [Embedded, grid](Embedded.txt) | Closing the flue reduced the measured fire from 5,182 W to zero. Opening it, the sash and door yielded 4,052 W in the next exterior view. The cup delivered 132 g. The host left at hearth tick 196 and returned at tick 310 with 7,759 J less fuel. A new process also opened a copy of this saved world through `--resume`. |
| [Listen host, grid](Listen.txt) | Two players requested the same parcel. One succeeded. The guest could lift and [replace the beam](guest.png). The owner's attempt to deliver it during guest checkout failed. Closing the flue from the guest window stopped the measured fire in the host window. Reopening it restored positive output. |
| [Dedicated host, traditional profile](Dedicated.txt) | Both windows used loopback TCP. The guest observed the host's placement, loaded fuel and water, disconnected, then rejoined after the fire was extinguished. Both windows received generation 2 after reload, including the previously lit range, two piers and 384 g pan contents. |

Both paired runs rejected guest pause and save requests. The host travelled to the river while the guest was disconnected. On return, the installation clock had advanced and the fuel had decreased. The test compared 29 published fields on the paused save and after restoration. Exact agreement here covers the reported fields at their logged precision. `timberL` rounds reserved timber volume to litres, `outMl` is signed outward flow in mL/s and `visible=0` means the detailed readings were withheld. The text files group client log excerpts by process and include the runner's peak working set readings.

The occupancy source is the [installed cabin and workshop](../../../../game/gameplay/river_workshop.cpp). The [client](../../../../client/session/workshop_view.hpp) derives its local bounds tree from the same parts, adds up to four water surfaces separately and retains the exact frame inputs. The [shader](../../../../client/renderer/shaders/workshop.glsl) derives light, flame and a chimney cue from the published power, temperature, clock and shaft flow. Wind transport of individual plume parcels is outside this visual check. The cart indicates an exclusive reservation in the HUD. The two profiles share this terrain drawing path.

An early reconnect failed after two terrain excavations. The startup atlas builder required an unedited source. Startup now follows the same horizon recipe as world replacement, with cuts coming from local pages. The cold restart and paired reconnect checks exercise this correction. Visual inspection also caught grass growing through the slab and a distant ridgeline showing through a nearby camera. The corrected renderer clips decorative shoots over the foundation and resolves the distant silhouette before drawing observers.

Run the commands serially from the repository root on an interactive Windows desktop. Pass `-Build` to select another directory with matching executables, shaders and forest content.

```powershell
.\tests\Workshop.ps1 -Mode Embedded
.\tests\Workshop.ps1 -Mode Listen
.\tests\Workshop.ps1 -Mode Dedicated -Traditional
```
