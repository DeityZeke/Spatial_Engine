# C3 provenance is pinned to the reviewed commit. No runtime, test or build reads it.
# Use -Update to write. By default compare the existing register byte for byte.
param([switch]$Update)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$base='0308be55123851307b8fa9cd5844f524575ade0f'
$source='docs/Capability_Inventory.md'
$dest=Join-Path $root 'docs/C3_Migration.md'
$utf8=[Text.UTF8Encoding]::new($false)
$originalEncoding=[Console]::OutputEncoding
try {
    [Console]::OutputEncoding=$utf8
    $baseline=git -C $root show "${base}:$source"
    if($LASTEXITCODE){throw "Missing historical inventory at $base"}
} finally {
    [Console]::OutputEncoding=$originalEncoding
}
function Get-C3Rows($lines) {
    $rows=[ordered]@{}
    foreach($line in $lines){
        if($line -cnotmatch '^\| ([A-Z]+-\d{2,}) '){continue}
        $v=$line.Split('|').Trim()
        if($v.Length -ne 16 -or $rows.Contains($v[1])){throw "Invalid or duplicate ID in $line"}
        $rows[$v[1]]=$v
    }
    return $rows
}
function Get-C3Paths([string]$cell) {
    $paths=foreach($m in [regex]::Matches($cell,'\]\(([^)]+)\)')){
        '`'+($m.Groups[1].Value -replace '^\.\./','')+'`'
    }
    return ($paths -join ' / ')
}

# Responsibility and input obligations. Keep new production claims explicit per ID.
$families=[ordered]@{
    SP=@('Spatial discovery','Addressing, domain and revision services','Signed coordinates, placements, property channels and lineage','Expose committed query witnesses before and after a seam edit. Compare the expired-history fallback to a cold query.')
    GEO=@('Geometry','Shape providers and surface extraction','Domain poses, occupancy, material IDs and boundary evidence','Install actual providers at a stable site. Compare hits, openings and retained surfaces against the unchanged controls.')
    MAT=@('Material ownership','Assembly and stock transactions','Unique identities, support, density, receipts and energy','Commit transfers with the parent and receiving inventory. Check failure rollback and reload before exposing the operation.')
    HEAT=@('Thermal exchange','Solid and contact energy owners','Capacity, latent energy, facing areas and accepted heat','Schedule contacts and loss against finite stores. Publish temperatures with inventory and test extinction or separation.')
    FIRE=@('Combustion','Fuel, smoke and opening flow','Charge, oxygen, enthalpy, obstacles and outside conditions','Place the burning source and connected air on one clock. Check material, soot and heat after departure and return.')
    AIR=@('Atmosphere','Carrier, pressure and scalar solvers','Boundary geometry, resolution, conserved scalars and external forcing','Give each comparison its declared support and boundaries. Advance without a viewer and compare recovered inventories.')
    STEP=@('Atmospheric scheduling','Activation and solver work selection','Pressure evidence, arrival times, directed links and accepted inputs','Expose actual work and wake counts for the scheduled owner alongside a matched eager run.')
    WATER=@('Water','Stores, flow and in-flight transfers','Finite mass, energy, signed current, geometry and recipient ownership','Connect the named stores and crossings to the authority. Preserve pending delivery on reset, unload and replay.')
    RIG=@('Rigid motion','Body integration, support and contact','Mass, frames, witnesses, impulses and changing supports','Publish body poses with their material revision. Test cuts, wakes or release across an unattended interval.')
    DRIVE=@('Mechanical transmission','Shaft, bearing and contact solvers','Inertia, constraints, drive, load and work','Place the named drive under the owner clock. Exercise a load change and compare motion and work against the reference.')
    HYD=@('Hydraulic machinery','Coupled discharge and machinery','Head, packet ownership, gate geometry, torque and braking','Commit water delivery and shaft work together. Check restart with flow in transit and load applied.')
    TIME=@('Time','Clock mapping and physical oscillator','Accepted durations, forcing and deadlines','Inspect physical time separately from calendar and frame time. Test pause and resumed input history.')
    VIEW=@('Presentation','Renderer and observation preparation','Committed scene, camera, invalidations, shaders and presentation clocks','Expose the comparison on the same semantic view. Record matched motion, stationary frames and invalidations.')
    SND=@('Sound','Acoustic observation','Accepted emissions, listener pose, distance and material response','Publish source measurements to the listener. Compare physical history with sound on and off.')
    RUN=@('Runtime','Checkpoints, scheduling, publication and diagnostics','Generation, obligations, sessions and application acknowledgements','Exercise the named recovery or workload with an independent reader. Compare authoritative state and rejected inputs.')
    LAND=@('Terrain','Terrain recipe, edits and vegetation','Seed, recipe version, shape, stock, timber and foliage receipts','Install the named site in the shared recipe. Check deterministic discovery, edit accounting and restore after departure.')
}
$old=Get-C3Rows $baseline
$active=Get-C3Rows ([IO.File]::ReadAllLines((Join-Path $root $source)))
$counts=@{Ready=0;Trial=0;Checked=0;Live=0;Replay=0;World=0}
foreach($id in $old.Keys){
    if(!$active.Contains($id)){throw "Lost capability $id"}
    $v=$old[$id]
    if(!$families.Contains($id.Split('-')[0])){throw "Unmapped family $id"}
    $counts[$v[12]]++
    if($v[13] -eq 'Verified'){$counts.Checked++}
    if($v[14].StartsWith('[replay](')){$counts.Replay++}else{$counts.Live++}
    if($v[11] -eq 'Verified'){$counts.World++}
}
if($old.Count -ne 232 -or $counts.Ready -ne 36 -or $counts.Trial -ne 196 -or
   $counts.Checked -ne 232 -or $counts.Live -ne 63 -or $counts.Replay -ne 169 -or
   $counts.World -ne 214 -or $families.Count -ne 16){throw 'P2e provenance or parsing changed'}
$decision=@{Preserve='Adopt';Merge='Merge';'Reference only'='Reference'}
$body=[Collections.Generic.List[string]]::new()
$index=[Collections.Generic.List[string]]::new()
foreach($family in $families.Keys){
    $info=$families[$family]
    $index.Add("[$family](#$($family.ToLowerInvariant()))")
    $body.Add('')
    $body.Add("## $family")
    $body.Add('')
    $body.Add("**$($info[0])** uses $($info[1].ToLowerInvariant()). Inputs include $($info[2].ToLowerInvariant().Replace('ids','IDs')). $($info[3])")
    $body.Add('')
    $body.Add('| ID | Demonstrated behaviour | Local | Independent | P2e world | Decision | Authority | Game route | Shared lab | Ordinary | Combined | Qualified |')
    $body.Add('|---|---|---|---|---|---|---|---|---|---|---|---|')
    $detail=[Collections.Generic.List[string]]::new()
    foreach($id in $old.Keys){
        if(!$id.StartsWith("$family-")){continue}
        $v=$old[$id]
        $a=$active[$id]
        $world=if($v[14].StartsWith('[replay](')){'Replay'}else{'Live'}
        $prior=if($v[11] -eq 'Verified'){'P2e'}else{'Open'}
        $route='Open'
        $authority='Open'
        $ordinary='Open'
        $lab='Open'
        if($id -match '^RUN-(1[4-9]|20)$'){
            $authority='P1'
            $ordinary='Sessions'
        }
        $body.Add("| $id | $($v[3]) | $($v[12]) | $($v[13]) | $world | $($decision[$v[9]]) | $authority | $route | $lab | $ordinary | $prior | Open |")
        $detail.Add("| $id | $(Get-C3Paths $v[4]) | $($v[7]) | $($a[4]) | $($a[5]) | $($a[6]) / $($a[14]) | $($v[10]) | $($v[8]) |")
    }
    $body.Add('')
    $body.Add('| ID | P2e source | Historical fixture | Active source | Independent control | Measurement and world evidence | Required combined check | Bound or blocker |')
    $body.Add('|---|---|---|---|---|---|---|---|')
    $body.AddRange($detail)
}
$doc=@(
    '# C3 capability migration register'
    ''
    'The consolidation starts at `0308be55123851307b8fa9cd5844f524575ade0f` (local tag `pre-c3-post-p2e`). The earlier C3 observation studies keep their original meaning. [Inventory](Capability_Inventory.md) / [Local progress](Capability_Progress.md) / [Formal acceptance](Implementation_Status.md).'
    ''
    "**$($old.Count) behaviours in $($families.Count) families**. $($counts.Ready) Ready and $($counts.Trial) Trial. $($counts.Checked) independently checked within scope. $($counts.Live) Live and $($counts.Replay) Replay. $($counts.World) have a scoped combined check."
    ''
    ($index -join ' / ')
    ''
    '## Reading each family'
    ''
    'Each family identifies the responsible services, their inputs and the missing integration work. Read the two tables together by ID. The second names each implementation and the specific scenario to repeat. The original paths and fixtures refer to the pinned commit. Follow the live links for current files and the historical measurements. An em dash indicates no separate entry in the original inventory.'
    ''
    '- Local and Independent describe the historical implementation and its independent control. Live includes the persistent Terrain survey. Replay required a saved site and could use a temporary host. The control may require a GPU or desktop where stated in its evidence.'
    '- Adopt, Merge and Reference preserve the inventory decisions. A reference comparison still requires coverage of its behaviour. Shared authority, game access, a playable shared laboratory and ordinary Riverlands play are assessed separately.'
    '- P1 and Sessions indicate the existing bounded shared session implementation. Combined P2e means a scoped historical world check. Production qualification requires separate evidence. Open means no credit yet for that column, including cases where only the earlier test host demonstrates a behaviour.'
    '- For an open row, use the family prerequisite and the row-specific check and limits together. Preserve the owner and original control. Run a matched headless case, then test the authorized action, departure, return and reload against it before claiming common-world coverage.'
    ''
    'Run [the generator](../scripts/c3_register.ps1) in Windows PowerShell with `-Update` after changing the mapping or moving linked source. Omit the switch to check for drift. Regeneration requires the historical commit in local Git history.'
    $body
    ''
) -join [char]10
if($Update){[IO.File]::WriteAllText($dest,$doc,$utf8)}
elseif([IO.File]::ReadAllText($dest) -cne $doc){throw 'C3 register is stale. Review and regenerate.'}
"Checked $($old.Count) C3 rows in $($families.Count) families at $base."
