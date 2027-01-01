# Build only the standalone content tool when the runtime bundle is absent.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$build = Join-Path $root 'build-voxel-tool'
& (Join-Path $root 'Build.ps1') -ToolsOnly
$cache = Join-Path $env:LOCALAPPDATA 'SpatialEngine\tools'
$compiler = (Get-ChildItem "$cache\llvm\*\bin\clang++.exe" | Sort-Object FullName -Descending | Select-Object -First 1).FullName
$cmake = (Get-ChildItem "$cache\cmake\*\bin\cmake.exe" | Sort-Object FullName -Descending | Select-Object -First 1).FullName
$env:PATH = "$(Split-Path $compiler);$cache\ninja;$env:PATH"
& $cmake -S $root -B $build -G Ninja "-DCMAKE_CXX_COMPILER=$compiler" -DCMAKE_BUILD_TYPE=Release -DSPATIAL_PREVIEW=OFF
if ($LASTEXITCODE) { throw 'Make Voxel Object configuration failed.' }
& $cmake --build $build --target voxel_object --parallel 4
if ($LASTEXITCODE) { throw 'Make Voxel Object build failed.' }
