# Seven levels over an edited ravine

**VIEW-12** · [Moving probes](../../tests/seam_window.cpp) · [Shared benchmark window](../ren_window.hpp) · [Earlier residency trial](Renderer_Comparison.md#nested-working-set)

A 904 m eastward trip and return crosses seven nested height grids after opening a cave in western GEO1 geology. The ordinary pick at station 18 lowers the sampled roof from 47.9767 m to 39 m. The journal refreshes 13 of 448 cached pages. A reversal revisits the opening and returning the cut restores the original height. All 22 positions matched complete page rebuilds.

Twenty spokes per view sample at one metre intervals out to 1,480 m. The reference is the direct surface or, for a hole, the uppermost available floor. Across **2,480** changes of pitch, the maximum absolute change in height error between adjacent samples was **18.2002 m** with a hard switch. Blending over the outer eight intervals of each level reduced this to **9.07602 m**. Maximum angular error of the sampled skyline stayed at **2.16991°**. The test checks limits of 18.3 m, 9.1 m and 0.038 radians for this fixed route. These are regression limits from the experiment. Neither method is adequate for representing passage under an overhang.

Run `seam_window_tests` with no arguments or with the two WQ7 spring archives. The generated and two archived routes produced the same readings. The comparison is numerical, restricted to known samples and a single-valued surface. Blending is opt-in in the CPU benchmark. No live GPU path, collision or operational water surface changes.
