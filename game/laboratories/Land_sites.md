# Geology and landform stations

In Riverlands press **F10**, choose **Geology** or **Landforms**, then select a [station](land_stations.inl). Use the controls while the station is held. Space starts a 60-second station budget. The measurements change on accepted commands and stay fixed between them. Backspace resets that site. The [shared laboratory guide](README.md) covers host permissions and world saves.

## Geology

| Station | Operation and expected measurement |
|---|---|
| Cave connectivity | K cycles the main chamber, lower cave, upper cave and isolated eastern pocket. The first path takes 59 unit steps from the entrance. V changes world width among 1, 4, 16 and 64 km. X removes or restores one cubic metre of copper ore. The width comparison reapplies this edit in the selected local recipe. |
| Survey picking | V prepares the unit-cell cache. X mines the near copper face or returns its parcel. Look for a 3.5 m hit changing to 4.5 m. The affected cache entry becomes unknown until prepared again. T inspects a vertical column through the original cell. C reloads the survey without the cache. |
| Cross-boundary tunnel | X cuts the central wall of two bedded regions or returns the recovered rock. The initial cut removes 15.5 m³. It exposes 6.5 m² across the common boundary. V selects a different lip while the wall is intact. |
| Crossing excavations | X cuts a box and V cuts a wedge. Try both orders. Each second operation recovers only newly exposed material. Press the key for the most recent cut again to undo it. |
| Bent tiles | J changes corner heights, V switches diagonals and K changes the bend. X cuts or restores a knot. Restore it before changing the recipe. The displayed height comes from a ray against the resulting surface. |
| Inclined beds | X imprints a shaped tile on two inclined charts. V deepens the shared centre by 0.625 m. Compare the two volumes and masses. Equal volumes can contain different materials. C reloads both charts together. |
| Tower and east mesa | K cycles survey views 45, 43 and 22 at the tower joint, fitted mesa and layered crossing. X cuts the selected surface and C reloads the local survey. The tower and mesa share one chart’s inventory. |

## Landforms

| Station | Operation and expected measurement |
|---|---|
| Western territories | K advances through nine historical views and sixteen regional sample points. Compare the original seeded territory and blend against the newer altitude-sensitive habitat at the same horizontal position. V changes the seed. J samples 100 m higher. Warmth and moisture are generation inputs. |
| Regenerate survey tiles | K advances through 144 tiles. V includes or omits local features. C repeats the calculation. Each operation compares all 1,089 stations of the selected tile with and without feature culling. |
| Crown Massif | K chooses uplift, incised, rugged or wild relief. V switches between regional seeds 3701 and 7793. Inspect the peak, total height range and number of stations below 92 m across the 385 by 385 sheet. The 92 m contour supplies no liquid inventory. |

## Evidence and scope

The [server models](land_sites.cpp) instantiate bounded copies of existing survey owners. Their edits stay local. The cave search uses six face neighbours within a 96 by 96 by 128 cell window. “Isolated” applies only inside that window. The tile and mountain comparisons report sampled geometry. The massif site retains only the summaries of the selected profiles. A world save uses the [bounded input history](Replay_stations.md), so loading can repeat expensive preparations.

[Land tests](../../tests/land_sites.cpp) check all four extents, ore transfer, cached and direct picks, the edited column, tunnel volumes, overlapping edits, paired chart integrals, native reloads, the sixteen territory IDs and repeatable relief. The [catalogue tests](../../tests/shared_stations.cpp) exercise controls through the shared station owner. Use the [migration register](../../docs/C3_Migration.md#land) for the original controls and remaining verification work.
