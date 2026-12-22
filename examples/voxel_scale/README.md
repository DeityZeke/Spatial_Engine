# Workshop yard · voxel scale study

[Open the offline comparison](index.html) in a browser. Pick Yard, Bucket or Lantern. Zoom and move the pointer over a detail to inspect the same position in all four views. Click a view to enlarge it, use the left and right arrow keys to cycle through scales, and press Esc to return.

| Approximate label | Exact cell edge | Grid level | Cells per metre | Yard image |
|---|---:|---:|---:|---|
| 2 mm | 1.953125 mm | −9 | 512 | [View](images/yard-2.png) |
| 4 mm | 3.90625 mm | −8 | 256 | [View](images/yard-4.png) |
| 8 mm | 7.8125 mm | −7 | 128 | [View](images/yard-8.png) |
| 16 mm | 15.625 mm | −6 | 64 | [View](images/yard-16.png) |

![Four matching views of the workshop yard at different voxel scales](preview.png)

The engine's minimum target remains level −10 (0.9765625 mm). The owner will choose the game's everyday resolution. Compare the thin wire of the bucket, rivets, lamp loop, sloping cap, circular log ends and blades of grass before choosing. For example, notice the gaps in the [8 mm handle](images/bucket-8.png) and compare the [4 mm view](images/bucket-4.png).

## What this shows

[study.cpp](study.cpp) rebuilds the same 3 × 1.5 × 2 m yard at each pitch. It samples material at cell centres on a fixed grid, then traces actual voxel faces with matched cameras, lighting and procedural seed. The scene has a 9 mm bucket wire, 16 mm rivets and a 10 mm lamp loop. Each 1200 × 800 image uses nine primary samples per pixel. The viewer displays the stored images locally.

A feature can vanish or break into disconnected cells depending on its size and grid alignment. Thickening a feature, changing its orientation, using conservative coverage or adding local fine detail could change the result. Centre sampling has no guarantee of watertightness or structural connectivity. Compare aligned and offset objects, movement, gameplay interactions and actual costs in future engine tests. This visual study makes no storage, rendering performance or simulation claims. Water and lantern light are illustrative. The scene has fixed viewpoints and no gameplay.

## Reproduce

From this directory with a C++20 compiler, run the executable in a separate output directory. It writes 12 binary RGB PPM files. The optional `--quick` argument produces smaller previews. Example for Windows PowerShell with LLVM-MinGW on the path:

```powershell
$study = (Get-Location).Path
$output = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
clang++.exe -std=c++20 -O3 -static study.cpp -o "$output\study.exe"
if ($LASTEXITCODE) { throw 'Compilation failed' }
Push-Location -LiteralPath $output.FullName
try {
    & .\study.exe
    if ($LASTEXITCODE) { throw 'Rendering failed' }
} finally { Pop-Location }
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "$study\Convert-Study.ps1" -InputDirectory $output.FullName
```

The last command uses Windows PresentationCore to replace the gallery PNGs. The C++ renderer itself uses only the standard library. On Linux, compile with `c++ -std=c++20 -O3 -pthread study.cpp -o study` and use a PPM reader. Only the Windows path has been exercised. The temporary compiler used for the initial render was LLVM-MinGW Clang 23.1.8. No compiler or external project is required to view the included gallery.
