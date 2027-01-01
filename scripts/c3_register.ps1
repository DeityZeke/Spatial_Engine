# C3 provenance is pinned to the reviewed commit. No runtime, test or build reads it.
# Use -Update to write. By default compare the register ignoring newline style.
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
$extra=[IO.File]::ReadAllText((Join-Path $root 'docs/C3_Controls.md'))
$sources=git -C $root ls-tree -r --name-only $base -- tests examples benchmarks
if($LASTEXITCODE){throw 'Cannot enumerate historical controls'}
$candidates=@($sources | Where-Object {$_ -match '^(tests|examples|benchmarks)/[^/]+\.(cpp|hpp|mvx)$'})
$priorLinks=$baseline -join [char]10
$unlisted=@($candidates | Where-Object {!$priorLinks.Contains($_)})
if($candidates.Count -ne 448 -or $unlisted.Count -ne 227){throw 'Unexpected historical source inventory'}
foreach($path in $unlisted){
    if(!$extra.Contains("](../$path)") -or !(Test-Path -LiteralPath (Join-Path $root $path))){
        throw "Historical control unaccounted for: $path"
    }
}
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
# Match station definitions, not filenames. Every mapping grants a bounded
# route only. Deliberately keep formal and production evidence separate.
$stations=@{}
$routes=@{}
$diagnostics=@{}
$flags=@{}
$places=[Collections.Generic.List[string]]::new()
$modes=[Collections.Generic.List[string]]::new()
function Add-C3Route($table,[string]$id,[string]$value){
    if(!$old.Contains($id)){throw "Station references unknown ID $id"}
    if(!$table.ContainsKey($id)){$table[$id]=@()}
    if($value -notin $table[$id]){$table[$id]+=$value}
}
$trials=@{}
$enum=[regex]::Match([IO.File]::ReadAllText((Join-Path $root 'game/laboratories/stations.hpp')),
                     '(?s)enum class Trial : unsigned \{(.*?)\};').Groups[1].Value
$enum+=" " + [IO.File]::ReadAllText((Join-Path $root 'game/laboratories/replay_ids.inl'))
foreach($m in [regex]::Matches($enum,'(\w+)\s*=\s*(\d+)')){
    $trials.Add($m.Groups[1].Value,[int]$m.Groups[2].Value)
}
# Classify by the purpose of the actual fixture, independently of its
# publication route. These stable trial IDs remain isolated on the server.
$diagnosticTrials=@(134,135,81,82,83,84,86,87,100,101,102,107,108,109,110,111,112,113,200,201,207,208,209,250,251,252,253,235,236,237)
$domainTrials=@(14,20,21,22,23,24,25,26,27,30,31,32,33,34,35,36,37,43,50,90,91,130,131,132,133,160,164,165,169,172,60,61,62,63,64,65,66,67,70,71,73,74,75,103,104,105,106,230,231,232,233,234)
$assigned=[Collections.Generic.HashSet[int]]::new()
foreach($path in 'game/laboratories/stations.hpp','game/laboratories/replay_stations.inl',
                 'game/laboratories/land_stations.inl','game/laboratories/geometry_stations.inl',
                 'game/laboratories/air_drive_stations.inl'){
    foreach($line in [IO.File]::ReadAllLines((Join-Path $root $path))){
        if($line -notmatch '^\s*\{Trial::'){continue}
        if($line -notmatch '^\s*\{Trial::\w+,(-?\d+),(-?\d+),"([^"]+)","([^"]+)","([^"]+)","([^"]+)"'){
            throw "Unparsed station $line"
        }
        $x,$z,$section,$title,$ids,$keys=$Matches[1],$Matches[2],$Matches[3],$Matches[4],$Matches[5],$Matches[6]
        foreach($id in $ids.Split(' ')){Add-C3Route $stations $id $title}
        $symbol=[regex]::Match($line,'Trial::(\w+)').Groups[1].Value
        $number=$trials[$symbol]
        if(!$number -or !$assigned.Add($number)){throw "Bad save ID for $symbol"}
        $type=if($number -in $diagnosticTrials){'Diagnostic'}elseif($number -in $domainTrials){'Controlled'}else{'Instrument'}
        $places.Add("| $section | $number | $title | $x, $z | $ids | $keys | $type |")
    }
}
foreach($line in [IO.File]::ReadAllLines((Join-Path $root 'client/ui/comparison_routes.hpp'))){
    if($line -notmatch '^\s*\{"'){continue}
    if($line -notmatch '^\s*\{"([^"]+)",\s*"([^"]+)",\s*"--([^"]+)",\s*"([^"]+)"'){
        throw "Unparsed comparison $line"
    }
    $section,$title,$flag,$ids=$Matches[1],$Matches[2],$Matches[3],$Matches[4]
    $flags[$flag]=$title
    $modes.Add("| $section | $title | ``--$flag`` | $ids |")
    foreach($m in [regex]::Matches($ids,'([A-Z]+)-([0-9.,]+)')){
        foreach($span in $m.Groups[2].Value.Split(',')){
            $pair=$span -split '\.\.'
            foreach($n in [int]$pair[0]..[int]$pair[-1]){
                Add-C3Route $routes ('{0}-{1:00}' -f $m.Groups[1].Value,$n) ('`--'+$flag+'`')
            }
        }
    }
}
foreach($line in [IO.File]::ReadAllLines((Join-Path $root 'client/diagnostics/technical.hpp'))){
    if($line -match '^\s*\{"([^"]+)","([A-Z]+-\d+)"'){
        Add-C3Route $diagnostics $Matches[2] $Matches[1]
    }
}
# Supplemental controls reached by keyboard inside the modes above. Source
# labels retain the exact sequence and the original independent comparison.
$more=@{
    terrain='SP-01 SP-14 AIR-20 AIR-21 LAND-09 LAND-11 LAND-13 LAND-14 LAND-15 LAND-16 LAND-17 LAND-18 LAND-19 LAND-20 LAND-21 LAND-22 LAND-23 LAND-25 LAND-26 LAND-27 LAND-28 LAND-29 VIEW-13 VIEW-14 VIEW-16 VIEW-17 VIEW-18 VIEW-19 VIEW-20 VIEW-21 VIEW-22'
    clearing='GEO-01 HEAT-03 HEAT-04 FIRE-02 FIRE-04 FIRE-05 RUN-02 RUN-03 RUN-05 VIEW-02 VIEW-09'
    'thermal-lab'='MAT-02 RUN-01'
    'air-lab'='RUN-04'
    village='VIEW-10'
}
foreach($flag in $more.Keys){
    if(!$flags[$flag]){throw "Unknown comparison $flag"}
    foreach($id in $more[$flag].Split(' ')){Add-C3Route $routes $id ('`--'+$flag+'`')}
}
$oldCommands=git -C $root grep -h -E '^call ' $base -- 'games/*/*.cmd'
if($LASTEXITCODE -or $oldCommands.Count -ne 82){throw 'Historical shortcut audit failed'}
foreach($line in $oldCommands){
    $flag=$line.Trim().Split(' ')[-1]
    if($flag -in 'microvoxel','traditional_3d'){$flag='clearing'}
    if($flag -notin 'host','embedded','connect' -and !$flags[$flag]){throw "Missing shortcut $flag"}
}
$open=[Collections.Generic.List[string]]::new()
$classified=@($diagnosticTrials+$domainTrials | Sort-Object -Unique)
if($classified.Count -ne ($diagnosticTrials.Count+$domainTrials.Count) -or
   @($classified|Where-Object {!$assigned.Contains($_)}).Count){throw 'Invalid trial classification'}
$installed='LAND-03 LAND-25 LAND-26 LAND-27 MAT-06 HEAT-04 HEAT-09 FIRE-01 FIRE-02 FIRE-04 FIRE-05 WATER-02 WATER-04 WATER-05'.Split(' ')
$sessionIDs='RUN-14 RUN-15 RUN-16 RUN-17 RUN-18 RUN-19 RUN-20 LAND-03 LAND-25 LAND-26 LAND-27 LAND-28 LAND-29'.Split(' ')
$views='VIEW-15 VIEW-18 VIEW-19 VIEW-20 VIEW-21 VIEW-22 VIEW-23 VIEW-24 RUN-05'.Split(' ')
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
    $body.Add('| ID | Demonstrated behaviour | Local | Independent | P2e world | Decision | Authority | Game route | Shared lab | Ordinary | Combined | Qualified | Physical | Save | Remote |')
    $body.Add('|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|')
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
        if($routes[$id]){$route=$routes[$id] -join ' / '}
        if($stations[$id]){
            $authority='Trial'
            $lab=$stations[$id] -join ' / '
            $route=if($routes[$id]){"F10 / $route"}else{'F10'}
        }
        if($diagnostics[$id]){
            $route='Diagnostic / '+($diagnostics[$id] -join ' / ')
            $authority='Control'
        }
        if($id -in $sessionIDs){
            $authority='P1'
            $ordinary=if($family -eq 'LAND'){'Shared subset'}else{'Sessions'}
            $route=if($routes[$id]){"Play / $route"}else{'Play'}
        }
        if($id -in 'RUN-02','RUN-03','RUN-04'){
            $authority='Session'
            $ordinary='Sessions'
            $route="Play / $route"
        }
        if($id -in $views){
            $authority='Observer'
            $ordinary=if($id -in 'VIEW-23','VIEW-24'){'Opt-in'}else{'Display'}
            $where=if($id -in 'VIEW-23','VIEW-24'){'Riverlands study'}elseif($id -eq 'RUN-05'){'F3 then F4'}else{'Play'}
            $route=if($routes[$id]){"$where / $route"}else{$where}
        }
        if($family -eq 'VIEW' -and $authority -eq 'Open' -and $route -ne 'Open'){$authority='Local view'}
        $physical=$save=$remote='Open'
        if($family -eq 'VIEW' -or $id -eq 'RUN-05'){
            $physical=$save='N/A'
        }elseif($ordinary -eq 'Sessions'){
            $physical='N/A'
            $remote='Session'
            $save=if($id -in 'RUN-02','RUN-03','RUN-14','RUN-15'){'Session'}else{'N/A'}
        }elseif($ordinary -eq 'Shared subset'){
            $physical=$save=$remote='P1'
        }
        if($id -in 'GEO-06','GEO-08','MAT-03','RIG-03'){
            $ordinary='Objects'
            $authority='World'
            $physical=$save=$remote='Site'
            $prior='Site'
            $route="Objects / $route"
        }
        if($id -in 'HYD-01','HYD-02','HYD-03','HYD-04','HYD-05'){
            $ordinary='Mill'
            $authority='World'
            $physical=$save=$remote='Site'
            $prior='Site'
            $route="Mill / $route"
        }
        if($id -in $installed){
            $ordinary='Workshop'
            $authority='World'
            $physical=$save=$remote='Site'
            $prior='Site'
            $route="Yard / $route"
        }
        if($route -eq 'Open'){$open.Add($id)}
        $body.Add("| $id | $($v[3]) | $($v[12]) | $($v[13]) | $world | $($decision[$v[9]]) | $authority | $route | $lab | $ordinary | $prior | Open | $physical | $save | $remote |")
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
    "The catalogue has **$($places.Count) shared stations** touching **$($stations.Count) IDs** in a bounded trial or diagnostic, plus **$($modes.Count) local comparison routes** and **$($diagnostics.Count) technical controls**. **$($open.Count) rows lack an identified graphical route.** Local coverage and a partial station each fall short of full common-world qualification."
    ''
    '[Shared stations](#shared-stations) / [Local comparisons](#local-comparisons) / [Missing routes](#missing-routes)'
    ''
    "The [supplemental audit](C3_Controls.md) maps $($unlisted.Count) additional historical controls and identifies the existing readers for local and shared saves."
    ''
    '## Workshop scope'
    ''
    'The [installation](../game/gameplay/river_workshop.cpp) at 5 through 9 covers **14 bounded slices**, ten newly ordinary and four expanded. The [mills](Shared_Riverlands.md#watermills) add five more and [workshop objects](Shared_Riverlands.md#workshop-objects) cover four, bringing ordinary access to **44** IDs. **188** lack that evidence. No whole capability has production qualification. See [the report](Consolidation_Report.md) for the ledger, independent controls and omissions.'
    ''
    '- World and Site mean only the installed path. The final three columns track physical participation, restoration and remote access for ordinary play. Session and P1 retain earlier subset evidence. N/A marks displays with no persistent physical identity, host operations with no body to install and ephemeral observer or network work that cannot be restored as world state. Open includes unassessed cases. Trial experiments have separate persistence and host controls. Combined Site is the [common-world test](../tests/river_workshop.cpp) plus [owner checks](../tests/river_hearth.cpp) and [graphical route](../tests/Workshop.ps1).'
    '- LAND-03/25/26/27 cover fitted terrain, intact excavation and the felled oak. MAT-06 covers saw, splitting and a finite charge. HEAT-04/09 cover exchange and the fixed range. FIRE-01/02/04/05 cover the local shaft, layers, tracer and restricted burn. WATER-02/04/05 cover pan, cup transfer and gravity discharge. Site does not certify moving a hot pan, pane runoff, regional atmosphere or general construction.'
    '- HYD-01 through HYD-05 cover the installed gate, fixed gearing, loaded shaft, discrete rack coupling and delayed race. See [native controls](../tests/river_mill.cpp), [authority](../tests/mill_session.cpp) and [desktop checks](../tests/RiverMills.ps1). The two equal-area tanks use a fixed race delay and a mean jet. Governors, arbitrary networks and general race geometry remain outside this scope.'
    '- GEO-06 and GEO-08 cover [shaped inspection, shared instances and local detachment](../game/gameplay/Authored_scene.md). MAT-03 covers cut overlap, budget, competing actions and revision checks. RIG-03 covers [guided gravity](../tests/material_scene.cpp) after support release. [Recovery, restart and peers](../benchmarks/results/c3i/README.md) exercise all four. Arbitrary strokes, new cut facets, structural fracture, energy transfer and free rotation remain open. Preserve the Yard, Cut and transaction, Spinning cuboid and static bay controls.'
    ''
    '## Reading each family'
    ''
    'Each family identifies the responsible services, their inputs and the missing integration work. Read the two tables together by ID. The second names each implementation and the specific scenario to repeat. The original paths and fixtures refer to the pinned commit. Follow the live links for current files and the historical measurements. An em dash indicates no separate entry in the original inventory.'
    ''
    '- Local and Independent describe the historical implementation and its independent control. Live includes the persistent Terrain survey. Replay required a saved site and could use a temporary host. The control may require a GPU or desktop where stated in its evidence.'
    '- Adopt, Merge and Reference preserve the inventory decisions. A reference comparison still requires coverage of its behaviour. Shared authority, game access, a playable shared laboratory and ordinary Riverlands play are assessed separately.'
    '- P1 marks the original session support. Session covers atomic save publication, version checking and passive observation in the current host. Observer covers the client display and profiler. Local view means that a separate comparison is available, with no claim for that technique in the shared scene. Combined P2e means a scoped historical world check. Production qualification requires separate evidence. Open means no credit yet for that column.'
    '- F10 selects a shared Trial by its catalogue name. It exposes at least a subset of the row in a controlled frame. It may measure only one operation or one starting condition. Play denotes a session or observation path. Opt-in renderer controls retain their experimental status. A local argument opens a separate comparison inside the application.'
    '- Control denotes an isolated [technical diagnostic](../client/diagnostics/technical.hpp). These comparisons use local probes or workload drivers with independent state. They do not establish continuous server participation.'
    '- For an open row, use the family prerequisite and the row-specific check and limits together. Preserve the owner and original control. Run a matched headless case, then test the authorized action, departure, return and reload against it before claiming common-world coverage.'
    ''
    'Run [the generator](../scripts/c3_register.ps1) in Windows PowerShell with `-Update` after changing the mapping or moving linked source. Omit the switch to check for drift. Regeneration requires the historical commit in local Git history.'
    $body
    ''
    '## Shared stations'
    ''
    'Use **F10** and select the named station. The host controls the fixture. Space starts or holds the clock, Backspace resets that isolated experiment and 1 returns to Riverlands. These are instrumented local frames with numerical readings. The settings do not transfer stock to ordinary terrain. [Station definitions](../game/laboratories/stations.hpp) / [Headless controls](../game/laboratories/replay_stations.inl) / [Station implementation](../game/laboratories/stations.cpp) / [Replay implementation](../game/laboratories/replay_station.cpp) / [Shared tests](../tests/shared_stations.cpp) / [Replay tests](../tests/replay_station.cpp).'
    ''
    'See [bounded station recipes](../game/laboratories/Replay_stations.md) for clock rates, stop conditions, measurement details and assumptions.'
    ''
    'All stations support private, listen and dedicated hosts with lab access enabled. The Trial number is the stable save and wire ID. See the [station guide](../game/laboratories/README.md) for physical boundaries, checkpoints, restrictions and resets.'
    ''
    "Of the $($places.Count) original trials, **$($domainTrials.Count) Controlled** are intentionally bounded physical comparisons, **$($diagnosticTrials.Count) Diagnostic** probe algorithms, geometry, publication or workload, and **$($places.Count-$domainTrials.Count-$diagnosticTrials.Count) Instrument** expose physical experiments still awaiting installation. Classification follows primary purpose. All retain their instrument display. The installed workshop remains separate. F10 also offers two watermill bookmarks alongside the original controlled fixtures."
    ''
    '| Section | Trial | Station | X, Z | Related IDs | Controls | Purpose |'
    '|---|---|---|---|---|---|---|'
    $places
    ''
    '## Local comparisons'
    ''
    'The generator audits both sets of 41 historical shortcuts against the [comparison catalogue](../client/ui/comparison_routes.hpp) and the three session routes `--embedded`, `--host` and `--connect`. The old default Play opens as `--clearing`. The second oak and keyboard-only thermal and ridge experiments have explicit routes. Each local comparison retains its own boundaries, time and save semantics.'
    ''
    '| Section | Comparison | Direct argument | Primary IDs |'
    '|---|---|---|---|'
    $modes
    ''
    '## Missing routes'
    ''
    'An unexposed working part inside another solver earns no route credit here. Use each row above for its active implementation, retained control and required comparison. A diagnostic requires an actual query or measurement. A physical trial requires authoritative input, persistence and controlled observation.'
    ''
    $(if($open.Count){$open -join ', '}else{'Every ID has at least one candidate route. Treat the Trial, Control, Shared subset and comparison-only entries as incomplete until the row-specific combined work above passes on the active authority.'})
    ''
) -join [char]10
if($Update){[IO.File]::WriteAllText($dest,$doc,$utf8)}
elseif([IO.File]::ReadAllText($dest).Replace("`r`n","`n") -cne $doc){throw 'C3 register is stale. Review and regenerate.'}
"Checked $($old.Count) C3 rows in $($families.Count) families at $base."
