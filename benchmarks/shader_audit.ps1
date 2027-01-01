# Run after a complete Build.ps1 Release build on Windows.
[CmdletBinding()]
param([switch]$SummarizeOnly,[string]$BuildDir='build-unified')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$build = if ([IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $root $BuildDir }
$app = 'A_Simple_Little_World.exe'
$audit = Join-Path $build 'w11-shader'
$clients = @('microvoxel','traditional_3d')
$variants = @('control','optimized')
function Get-AuditSetting($name) {
    $row = $cache -match "^$($name):"
    if ($row.Count -ne 1) { throw "Missing $name in Release cache" }
    ($row[0] -split '=',2)[1]
}
function Invoke-AuditTool($tool, $arguments) {
    & $tool @arguments
    if ($LASTEXITCODE) { throw "$tool failed with $LASTEXITCODE" }
}
function Get-AuditOrder($client) {
    # Initial pair followed by two blocks in opposite orders.
    $order = @(0,1, 0,1,1,0, 1,0,0,1)
    if ($client -eq 'traditional_3d') { return $order | ForEach-Object { 1 - $_ } }
    return $order
}
function Invoke-AuditRuns {
    $cache = Get-Content "$build/CMakeCache.txt"
    $ninja = Get-Content "$build/build.ninja"
    $cc = Get-AuditSetting CMAKE_CXX_COMPILER
    $glsl = Get-AuditSetting GLSL_VALIDATOR
    # Extend only the timing filter in a local translation unit.
    $source = Get-Content -Raw -Encoding UTF8 "$root/client/renderer/vulkan/preview.cpp"
    $instrumented = $source.Replace('"terrain.spv"','"woodland.spv"').Replace('"geography.spv"','"inspection.spv"')
    if ($instrumented -eq $source) { throw 'Startup timer filter changed' }
    Set-Content -Encoding UTF8 preview.cpp $instrumented
    $preview = $ninja | Select-String '^build CMakeFiles/preview.dir/.+preview.cpp.obj:' -Context 0,6
    $includeLine = $preview.Context.PostContext -match '^  INCLUDES = '
    if ($includeLine.Count -ne 1) { throw 'Missing preview include paths in build.ninja' }
    $includes = [regex]::Matches($includeLine[0],'-I("[^"]+"|\S+)') | ForEach-Object { $_.Value.Replace('"','') }
    Invoke-AuditTool $cc (@('-O3','-DNDEBUG','-std=c++20','-c','preview.cpp','-o','preview.obj') + $includes)
    $rule = $ninja | Select-String '^build A_Simple_Little_World\.exe: ' -Context 0,5
    $link = $rule.Context.PostContext -match '^  LINK_LIBRARIES = '
    if ($link.Count -ne 1) { throw "Missing link rule for $app" }
    $inputs = ($link[0] -replace '^  LINK_LIBRARIES = ','') -split '\s+' -replace '^libpreview\.a$','preview.obj'
    foreach ($file in ($inputs -like '*.a')) { Copy-Item "$build/$file" . }
    Copy-Item "$build/CMakeFiles/a_simple_little_world.dir/apps/game_main.cpp.obj" 'game_main.obj'
    Invoke-AuditTool $cc (@('-static','game_main.obj','-o',$app) + $inputs)
    foreach ($asset in @('examples/Cast_iron_stove.mvx','docs/research/Microvoxel_Field_Lab_v0.13.html')) {
        New-Item -ItemType Directory -Force -Path (Split-Path $asset) | Out-Null
        Copy-Item "$root/$asset" $asset
    }
    foreach ($variant in $variants) {
        New-Item -ItemType Directory -Force -Path $variant | Out-Null
        $options = @('-V')
        if ($variant -eq 'optimized') { $options += '-Os' }
        foreach ($shader in @('woodland','inspection')) {
            $out = "$variant/$shader.spv"
            Invoke-AuditTool $glsl ($options + @("$root/client/renderer/shaders/$shader.comp",'-o',$out))
            if ($variant -eq 'control' -and (Get-FileHash $out).Hash -ne (Get-FileHash "$build/$shader.spv").Hash) {
                throw "Control differs from $shader.spv in build. Rebuild first."
            }
        }
    }
    $env:SPATIAL_PRESENT = 'immediate'
    $env:SPATIAL_STARTUP = '1'
    foreach ($bench in @('renderer-bench','asset-check')) {
        if ($bench -eq 'renderer-bench') { $shader = 'woodland' } else { $shader = 'inspection' }
        foreach ($client in $clients) {
            $order = Get-AuditOrder $client
            for ($i = 0; $i -lt $order.Count; ++$i) {
                $variant = $variants[$order[$i]]
                $dir = "$audit/$variant/$client-$shader-$i"
                New-Item -ItemType Directory -Force -Path $dir | Out-Null
                Copy-Item $app,"$variant/$shader.spv" $dir
                Write-Host "$client $shader $i $variant" (Get-Date -Format T)
                $flags = if ($client -eq 'traditional_3d') { "--traditional --$bench" } else { "--$bench" }
                $process = Start-Process "$dir/$app" $flags -WorkingDirectory $dir -PassThru -Wait -WindowStyle Hidden -RedirectStandardOutput "$dir/stdout.txt" -RedirectStandardError "$dir/stderr.txt"
                if ($process.ExitCode -ne 0) { throw (Get-Content "$dir/stderr.txt" -Raw) }
                $log = Get-Content -Raw "$dir/stdout.txt"
                if ($log -notmatch 'using immediate' -or $log -notmatch 'compute_pipeline_ms=') {
                    throw "Unexpected presentation or startup timing for $dir"
                }
            }
        }
    }
}

if (-not $SummarizeOnly) {
    New-Item -ItemType Directory -Force -Path $audit | Out-Null
    $present = $env:SPATIAL_PRESENT
    $startup = $env:SPATIAL_STARTUP
    Push-Location $audit
    try {
        Invoke-AuditRuns
    } finally {
        $env:SPATIAL_PRESENT = $present
        $env:SPATIAL_STARTUP = $startup
        Pop-Location
    }
}

# Treat any output change as a reason to inspect before reporting equality.
$starts = @()
$timings = @()
$captures = @()
$seen = @{}
$device = $null
foreach ($shader in @('woodland','inspection')) {
    foreach ($client in $clients) {
        $order = Get-AuditOrder $client
        $binary = $null
        foreach ($run in 0..9) {
            $variant = $variants[$order[$run]]
            $dir = "$audit/$variant/$client-$shader-$run"
            $executable = if ($SummarizeOnly -and !(Test-Path "$dir/$app")) { "$dir/$client.exe" } else { "$dir/$app" }
            $exe = (Get-FileHash $executable).Hash
            if ($binary -and $binary -ne $exe) { throw "Binary changed in $dir" }
            $binary = $exe
            $spv = (Get-FileHash "$dir/$shader.spv").Hash
            if ($spv -ne (Get-FileHash "$audit/$variant/$shader.spv").Hash) { throw "Module changed in $dir" }
            $log = Get-Content -Raw "$dir/stdout.txt"
            if ($log -notmatch 'using immediate') { throw "Unexpected presentation in $dir" }
            if ($log -notmatch 'Vulkan: ([^\r\n]+)') { throw "Missing GPU in $dir" }
            if ($device -and $device -ne $Matches[1]) { throw 'GPU changed' }
            $device = $Matches[1]
            if ($log -notmatch 'read_module_ms=(\S+) compute_pipeline_ms=(\S+)') { throw "Missing timer in $dir" }
            $starts += [pscustomobject]@{
                shader=$shader; client=$client; run=$run; variant=$variant; device=$device
                bytes=(Get-Item "$dir/$shader.spv").Length; read_module_ms=$Matches[1]; compute_pipeline_ms=$Matches[2]
                spirv_sha256=$spv; exe_sha256=$exe
            }
            $rows = Import-Csv (Get-Item "$dir/*.csv").FullName
            if ($rows | Where-Object { [int]$_.readback_B -ne 0 }) { throw "Measured readback in $dir" }
            if ($shader -eq 'woodland') {
                if ($rows.Count -ne 360) { throw "Incomplete replay in $dir" }
                foreach ($scene in ($rows | Group-Object scene)) {
                    if ($scene.Count -ne 120) { throw "Incomplete scene in $dir" }
                    $gpu = $scene.Group | ForEach-Object { [double]$_.gpu_compute_ms } | Sort-Object
                    $total = $scene.Group | ForEach-Object { [double]$_.total_ms } | Sort-Object
                    $timings += [pscustomobject]@{
                        shader=$shader; client=$client; run=$run; variant=$variant; view=$scene.Name; frames=120
                        compute_p50_ms=$gpu[59]; compute_p95_ms=$gpu[113]; total_p50_ms=$total[59]; total_p95_ms=$total[113]
                    }
                }
            } else {
                if ($rows.Count -ne 8) { throw "Incomplete inspection in $dir" }
                foreach ($row in $rows) {
                    if ($row.frames -ne 60) { throw "Incomplete asset view in $dir" }
                    $timings += [pscustomobject]@{
                        shader=$shader; client=$client; run=$run; variant=$variant; view=$row.view; frames=$row.frames
                        compute_p50_ms=$row.compute_p50_ms; compute_p95_ms=$row.compute_p95_ms
                        total_p50_ms=$row.total_p50_ms; total_p95_ms=$row.total_p95_ms
                    }
                }
            }
            $files = Get-ChildItem "$dir/*.ppm","$dir/*.village"
            if (($shader -eq 'woodland' -and $files.Count -ne 6) -or ($shader -eq 'inspection' -and $files.Count -ne 10)) {
                throw "Incomplete captures in $dir"
            }
            foreach ($file in $files) {
                $key = "$client-$($file.Name)"
                $hash = (Get-FileHash $file.FullName).Hash
                if ($run -eq 0) {
                    $seen[$key] = $hash
                    $captures += [pscustomobject]@{
                        client=$client; file=$file.Name; bytes=$file.Length; matches=10; sha256=$hash
                    }
                } elseif ($seen[$key] -ne $hash) {
                    throw "Capture changed in $dir at $key. Inspect before reporting equality."
                }
            }
        }
    }
}
$starts | Export-Csv -NoTypeInformation -Encoding ascii "$audit/startup.csv"
$timings | Export-Csv -NoTypeInformation -Encoding ascii "$audit/timings.csv"
$captures | Export-Csv -NoTypeInformation -Encoding ascii "$audit/captures.csv"
