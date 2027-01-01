# Compare matching --riverlands-study output directories. Reads the original
# pictures directly, without JPEG conversion or automatic registration.
param(
    [Parameter(Mandatory=$true)][string]$Before,
    [Parameter(Mandatory=$true)][string]$After,
    [switch]$Photos,
    [switch]$AllFrames
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$ref = @(Import-Csv -LiteralPath (Join-Path $Before 'frames.csv'))
$test = @(Import-Csv -LiteralPath (Join-Path $After 'frames.csv'))
if ($ref.Count -notin 816,1308 -or $ref.Count -ne $test.Count) { throw 'Incomplete Riverlands route' }
for ($i=0; $i -lt $ref.Count; $i++) {
    if ($AllFrames -and ($ref[$i].frame_hash -eq '0' -or !$ref[$i].frame_hash -or
                            $ref[$i].frame_hash -cne $test[$i].frame_hash)) {
        throw "Missing or different frame hash at row $i ($($ref[$i].scene) $($ref[$i].frame))"
    }
    foreach ($field in 'scene','frame','x','y','z','yaw','pitch','mode') {
        if ($ref[$i].$field -cne $test[$i].$field) { throw "Different $field at row $i" }
    }
}
if ($Photos) {
    $a = @(Get-ChildItem -LiteralPath $Before -File -Filter '*.ppm')
    $b = @(Get-ChildItem -LiteralPath $After -File -Filter '*.ppm')
    $count = if ($ref.Count -eq 1308) { 24 } else { 20 }
    if ($a.Count -ne $count -or $b.Count -ne $count) { throw "Expected $count captures per route" }
    foreach ($image in $a) {
        $match = Join-Path $After $image.Name
        if ((Get-FileHash -LiteralPath $image.FullName).Hash -ne (Get-FileHash -LiteralPath $match).Hash) {
            throw "Image changed at $($image.Name)"
        }
    }
}
function Measure-RouteQuantile ($values, $fraction) {
    $sorted = @($values | ForEach-Object { [double]$_ } | Sort-Object)
    $sorted[[math]::Ceiling($fraction * $sorted.Count) - 1]
}
# Keep all cold and transition rows in the raw files. Report frame zero
# separately and use a common four-frame warmup in each phase.
foreach ($version in 'before','after') {
    $rows = if ($version -eq 'before') { $ref } else { $test }
    foreach ($phase in ($rows | Group-Object scene)) {
        $first = $phase.Group[0]
        $samples = @($phase.Group | Where-Object { [int]$_.frame -ge 4 })
        $live = @($samples | Where-Object { $_.hit -eq '0' })
        $considered = $null
        $skipped = $null
        if ($live.Count -gt 0 -and $first.PSObject.Properties['considered']) {
            $considered = ($live | Measure-Object considered -Sum).Sum
            $skipped = ($live | Measure-Object skipped -Sum).Sum
        }
        [pscustomobject]@{
            scene = $first.scene
            version = $version
            first_ms = $first.total_ms
            samples = $samples.Count
            gpu_p50 = Measure-RouteQuantile $samples.gpu_ms .50
            gpu_p95 = Measure-RouteQuantile $samples.gpu_ms .95
            bin_p50 = $(if ($first.PSObject.Properties['bin_ms']) { Measure-RouteQuantile $samples.bin_ms .50 })
            wall_p50 = Measure-RouteQuantile $samples.total_ms .50
            wall_p95 = Measure-RouteQuantile $samples.total_ms .95
            hits = ($samples | Measure-Object hit -Sum).Sum
            upload_B = ($samples | Measure-Object upload_B -Sum).Sum
            allocated_B = $first.allocated_B
            considered = $considered
            skipped = $skipped
            skipped_percent = $(if ($considered) { 100 * $skipped / $considered })
            predicted = $(if ($first.PSObject.Properties['queued']) { ($phase.Group | Measure-Object queued -Sum).Sum })
            admitted = $(if ($first.PSObject.Properties['used']) { ($phase.Group | Measure-Object used -Sum).Sum })
            discarded = $(if ($first.PSObject.Properties['discarded']) { ($phase.Group | Measure-Object discarded -Sum).Sum })
        }
    }
}
