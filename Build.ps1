param(
    [switch]$ToolsOnly,
    [switch]$Tours,
    [string]$BuildDir='build-unified',
    [ValidateSet('Debug','Release')][string]$Configuration='Release'
)
$ErrorActionPreference = 'Stop'
$cache = Join-Path $env:LOCALAPPDATA 'SpatialEngine\tools'
New-Item -ItemType Directory -Force -Path $cache | Out-Null

function Get-SpatialTool($name, $url, $digest, $file) {
    $dir = Join-Path $cache $name
    $expected = Join-Path $dir $file
    $archive = Join-Path $cache "$name.zip"
    if (!(Test-Path -LiteralPath $expected)) {
        if (!(Test-Path -LiteralPath $archive) -or (Get-FileHash $archive).Hash -ne $digest) {
            curl.exe -fLsS --retry 3 $url -o $archive
            if ($LASTEXITCODE) { throw "Download failed for $name" }
        }
        if ((Get-FileHash $archive).Hash -ne $digest) { throw "Checksum failed for $name" }
        New-Item -ItemType Directory -Force -Path $dir | Out-Null
        tar.exe -xf $archive -C $dir
        if ($LASTEXITCODE -or !(Test-Path $expected)) { throw "Extraction failed for $name" }
    }
    return $expected
}
$gh = 'https://github.com'
$compiler = Get-SpatialTool llvm "$gh/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-x86_64.zip" '3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797' 'llvm-mingw-20261215-ucrt-x86_64\bin\clang++.exe'
$cmake = Get-SpatialTool cmake "$gh/Kitware/CMake/releases/download/v4.5.2/cmake-4.5.2-windows-x86_64.zip" '146cb18047db605762c0ac1297fc52236d6d03ac0b866a40bbd680534d96d01d' 'cmake-4.5.2-windows-x86_64\bin\cmake.exe'
$ninja = Get-SpatialTool ninja "$gh/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip" '07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65' 'ninja.exe'
$glsl = Get-SpatialTool glsl "$gh/KhronosGroup/glslang/releases/download/16.7.0/glslang-16.7.0-windows-x86_64-release.zip" '33ac52645145fe2f31f4d7bd451d9b5b8843a38d43efb8945aab49cc9fe28ae1' 'bin\glslang.exe'
$headers = Get-SpatialTool headers 'https://codeload.github.com/KhronosGroup/Vulkan-Headers/zip/refs/tags/v1.4.321' 'cace1d5832fc00287c9b10b27577c41033b2c86434e884eef5c8dcea098d5118' 'Vulkan-Headers-1.4.321\include\vulkan\vulkan.h'
if ($ToolsOnly) { return }
$build = if ([IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $PSScriptRoot $BuildDir }
$build = [IO.Path]::GetFullPath($build)
$snapshot = (Join-Path $PSScriptRoot 'snapshots') + '\'
if (($build+'\').StartsWith($snapshot,[StringComparison]::OrdinalIgnoreCase)) {
    throw 'The snapshots folder is read only. Select a different output directory.'
}
$env:PATH = "$(Split-Path $compiler);$(Split-Path $ninja);$env:PATH"
$include = Split-Path (Split-Path $headers)
& $cmake -S $PSScriptRoot -B $build -G Ninja "-DCMAKE_CXX_COMPILER=$compiler" "-DGLSL_VALIDATOR=$glsl" "-DVK_INCLUDE=$include" "-DCMAKE_BUILD_TYPE=$Configuration"
if ($LASTEXITCODE) { throw 'Configuration failed' }
& $cmake --build $build
if ($LASTEXITCODE) { throw 'Build failed' }
& (Join-Path (Split-Path $cmake) ctest.exe) --test-dir $build --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed' }
if ($Tours) {
    & "$build\A_Simple_Little_World.exe" --tour "$build\microvoxel"
    if ($LASTEXITCODE) { throw "Grid tour failed" }
    & "$build\A_Simple_Little_World.exe" --traditional --tour "$build\traditional_3d"
    if ($LASTEXITCODE) { throw "Mesh tour failed" }
}
