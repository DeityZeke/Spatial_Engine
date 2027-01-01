#pragma once
#include <string>

namespace clearing::ui {
struct Diagnostic {const char *title,*ids,*detail;};
inline constexpr Diagnostic diagnostics[]{
    {"Shaped rays","SP-12","Compare ordered, masked and packet rays against the same sculpted surfaces."},
    {"Coverage masks","SP-13","Check CPU and Vulkan coverage and neighbour masks. Includes GPU readback."},
    {"Four object pitches","VIEW-01","Compare the same object at nominal 2, 4, 8 and 16 mm."},
    {"Vulkan face reconstruction","VIEW-11","Compare aligned quads and terrain strips in an isolated offscreen pass."},
    {"Nested terrain grids","VIEW-12","Compare retained and rebuilt seven-level height windows during motion and edits."},
    {"Survey restart","RUN-10","Unload and restore a saved survey. Compare flow and checkpoints with an uninterrupted run."},
    {"Loopback recovery","RUN-12","Reconnect a local survey subscriber and check the replacement baseline."},
    {"Combined survey","RUN-13","Compare multiple readers and two geometry paths against the same survey history."}
};
std::string runDiagnostic(unsigned index);
}
