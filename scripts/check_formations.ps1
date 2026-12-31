# Audit the catalogue IDs, per-variant claims and computed summary.
# Also run check_docs.ps1 for the full repository link and anchor checks.
param([switch]$UpdateSummary)
$ErrorActionPreference='Stop'
$dir=Join-Path (Split-Path $PSScriptRoot) 'docs/research'
$source=Join-Path $dir 'Formation_Coverage.md'
$report=[IO.File]::ReadAllText($source).Replace("`r`n","`n")
$empty=[string][char]0x2014
$counts=[ordered]@{MT=14;RK=15;FL=15;KA=15;DR=13;PL=8;IC=16;VO=13;CO=14;WL=9}

function Read-FormationRows([string]$file,[int]$width) {
    $rows=@{}
    foreach($line in [IO.File]::ReadLines((Join-Path $dir $file))) {
        if ($line -cnotmatch '^\|\s*([A-Z]{2}-\d+)\s*\|'){continue}
        $id=$Matches[1]
        $cells=$line.Trim().Trim('|').Split('|').Trim()
        if ($cells.Length -ne $width -or $rows.ContainsKey($id) -or $cells -contains '') {
            throw "Malformed or duplicate $id in $file"
        }
        $rows[$id]=$cells
    }
    return $rows
}
function Test-FormationSequence($rows,$families) {
    $total=0
    foreach($family in $families.Keys) {
        foreach ($n in 1..$families[$family]) {
            $id='{0}-{1:00}' -f $family,$n
            if (!$rows.ContainsKey($id)) {throw "Missing $id"}
            $total++
        }
    }
    if($rows.Count -ne $total){throw 'Unexpected IDs. Review the catalogue and baseline counts together.'}
}

$catalogue=Read-FormationRows 'Geographical_Formations.md' 4
$regional=Read-FormationRows 'Regional_Associations.md' 4
$rows=Read-FormationRows 'Formation_Coverage.md' 13
Test-FormationSequence $catalogue $counts
Test-FormationSequence $rows $counts
Test-FormationSequence $regional @{RA=37}
foreach($entry in $regional.Values) {
    foreach ($ref in [regex]::Matches(($entry -join ' '),'\b[A-Z]{2}-\d\d\b')){
        if (!$regional[$ref.Value] -and !$catalogue[$ref.Value]){throw "Unknown reference $($ref.Value) in $($entry[0])"}
    }
}
foreach($id in $rows.Keys) {
    $v=$rows[$id]
    $name=$catalogue[$id][1].Split([char]0xb7)[0].Trim()
    if($v[1] -cne $name){throw "Mismatched authoring label $id"}
    if ($v[2] -cin 'Planned','Related') {
        if ($v[3..11] | Where-Object {$_ -cne $empty}){throw "Unimplemented $id claims a capability"}
        if ($v[2] -eq 'Planned' -and $v[12] -eq $empty) {continue}
    } elseif ($v[2] -cin 'Trial','Verified') {
        if($v[3] -cnotin 'Family','Site' -or $v[4] -cnotin $empty,'Yes' -or
           $v[5] -cnotin $empty,'1','2','3','4','5' -or
           ($v[6] -ne $empty -and $v[6] -cnotmatch '^(Base|Gorge|Red|East|West)(, (Base|Gorge|Red|East|West))*$') -or
           $v[7] -cnotin 'Cells','Beds','Sheet','Mixed','Profile' -or
           $v[8] -cnotin $empty,'Lab','World','Both' -or
           $v[9] -cnotin $empty,'Stock','Lab','World','Both' -or
           $v[10] -cnotin $empty,'Dry','Air','Water' -or
           $v[11] -cnotin $empty,'Air','Water') {throw "Invalid capability field in $id"}
        if ($v[7] -eq 'Profile' -and ($v[4] -ne 'Yes' -or
            ($v[5,6,8,9,10,11] | Where-Object {$_ -ne $empty}))) {
            throw "Unsupported profile credit in $id"
        }
        if (($v[11] -ne $empty -and $v[10] -ne $v[11]) -or
            ($v[2] -eq 'Verified' -and ($v[4] -eq $empty -or $v[12] -notmatch '\]\(\.\./\.\./tests/')) -or
            ($v[6] -eq $empty -and ($v[8] -in 'World','Both' -or $v[9] -in 'World','Both','Stock')) -or
            ($v[9] -eq 'Stock' -and ($v[8] -ne $empty -or $v[11] -ne 'Water')) -or
            ($v[5] -eq $empty -and ($v[8] -in 'Lab','Both' -or $v[9] -in 'Lab','Both')) -or
            ($v[9] -in 'Lab','World','Both' -and $v[9] -ne $v[8])) {throw "Unsupported evidence in $id"}
    } else {throw "Unknown status in $id"}
    if($v[12] -notmatch '\]\('){throw "Missing evidence link in $id"}
}

$summary=@(
    '| Family | IDs | Trial or verified | Family recipe | Headless | Geography | Terrain | Edits | Verified | Active water | Active air |'
    '|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|'
)
foreach($family in (@($counts.Keys)+'Total')){
    $c=[int[]]::new(10)
    foreach($v in $rows.Values){
        if ($family -ne 'Total' -and !$v[0].StartsWith("$family-")){continue}
        $c[0]++
        if($v[2] -in 'Planned','Related'){continue}
        $c[1]++
        if($v[3] -eq 'Family'){$c[2]++}
        foreach($i in 4..6){if($v[$i] -ne $empty){$c[$i-1]++}}
        if($v[8] -ne $empty){$c[6]++}
        if($v[2] -eq 'Verified'){$c[7]++}
        if($v[11] -eq 'Water'){$c[8]++}
        if($v[11] -eq 'Air'){$c[9]++}
    }
    $summary+="| $family | $($c -join ' | ') |"
}
$surveyEdits=@($rows.Values | Where-Object {$_[8] -in 'World','Both'}).Count
$labOnlyEdits=@($rows.Values | Where-Object {$_[8] -eq 'Lab'}).Count
$related=@($rows.Values | Where-Object {$_[2] -eq 'Related'}).Count
$planned=@($rows.Values | Where-Object {$_[2] -eq 'Planned'}).Count
$summary+=''
$summary+="**$($c[1]-$c[7]) trials and $($c[7]) scoped verifications** have a shape to inspect. Local editing applies to $surveyEdits IDs in Terrain and $labOnlyEdits more in Geography alone. The register also lists $related related controls missing a key property and $planned proposals."
$east=@($rows.Values | Where-Object {$_[6] -match 'East'})
$eastOnly=@($east | Where-Object {$_[5] -eq $empty -and $_[6] -eq 'East'} | ForEach-Object {$_[0]} | Sort-Object)
$summary+=''
$summary+="**$($east.Count) catalogue IDs** describe variants on the eastern sheet. Of those, $($eastOnly.Count) have evidence only here. Look for $($eastOnly -join ', ')."
$west=@($rows.Values | Where-Object {$_[6] -match 'West'} | ForEach-Object {$_[0]} | Sort-Object)
$summary+=''
$summary+="**$($west.Count) catalogue IDs** also occur in the [western survey](#western-survey). Look for $($west -join ', '). Count the eastern and western versions of FL-08 once in the overall total."

# The western template must keep all territories in each recorded plan.
$plans=Import-Csv -LiteralPath (Join-Path $dir '../../benchmarks/results/territories/plan.csv')
foreach($seed in 3701,7793,9187) {
    $cells=@($plans | Where-Object {$_.seed -eq $seed})
    if($cells.Count -ne 16 -or ($cells | Measure-Object -Property area_m2 -Sum).Sum -ne 16000000) {
        throw "Missing territory or area mismatch in seed $seed"
    }
    foreach($i in 0..15) {
        $part=@($cells | Where-Object {$_.id -eq $i})
        if ($part.Count -ne 1 -or $part[0].components -ne 1 -or
            [int]$part[0].largest_m2 -ne [int]$part[0].area_m2) {
            throw "Unexpected territory $i in seed $seed"
        }
    }
}

# Keep catalogue counts separate from occurrence counts. The archived
# comparison drops one placement at a time to measure its contribution.
$placements=Import-Csv -LiteralPath (Join-Path $dir '../../benchmarks/results/regional/placements.csv')
$mapping=[ordered]@{
    peak='MT-03';spur='MT-04';mesa='MT-09';gully='FL-04';tor='RK-08';knoll='PL-03';hollow='PL-07';fin='DR-08'
    drumlin='IC-06';kettle='IC-08';hummock='WL-08';dune='DR-03'
}
$seen=@{}
foreach($p in $placements) {
    if ($p.id -cnotmatch '^\d+$' -or $seen.ContainsKey($p.id) -or !$mapping.Contains($p.form) -or
        $p.changed_vertices -notmatch '^\d+$' -or [int]$p.changed_vertices -lt 0) {
        throw "Invalid placement $($p.id)"
    }
    $seen[$p.id]=$p
}
$summary+=''
foreach($prior in (Import-Csv -LiteralPath (Join-Path $dir '../../benchmarks/results/landscape/placements.csv'))) {
    $current=$seen[$prior.id]
    if (!$current -or $current.form -cne $prior.form -or $current.x -cne $prior.x -or $current.z -cne $prior.z) {
        throw "Lost or moved prior placement $($prior.id)"
    }
}
$summary+='The [placement control](../../benchmarks/results/regional/placements.csv) counts separate inputs for twelve profiles. Each input has one primary ID here, even when its relief also contributes to another form. The [WQ2 control](../../benchmarks/results/landscape/placements.csv) retains the earlier results.'
$summary+=''
$summary+='| Profile | Primary ID | Placed | Changed at least one station |'
$summary+='|---|---|---:|---:|'
$total=0
foreach($form in $mapping.Keys){
    $id=$mapping[$form]
    $items=@($placements | Where-Object {$_.form -ceq $form})
    if (!$items.Count -or $rows[$id][6] -notmatch 'East'){throw "Missing eastern evidence for $form"}
    $changed=@($items | Where-Object {[int]$_.changed_vertices -gt 0}).Count
    $summary+="| $form | $id | $($items.Count) | $changed |"
    $total+=$changed
}
$summary+="| Total | $empty | $($placements.Count) | $total |"
$pattern='(?s)<!-- formation totals -->.*?<!-- end formation totals -->'
if([regex]::Matches($report,$pattern).Count -ne 1){throw 'Expected one formation summary'}
$block=@('<!-- formation totals -->')+$summary+'<!-- end formation totals -->'
$next=[regex]::Replace($report,$pattern,($block -join "`n"))
if($next -cne $report){
    if(!$UpdateSummary){throw 'Stale formation totals. Run check_formations.ps1 -UpdateSummary'}
    [IO.File]::WriteAllText($source,$next,[Text.UTF8Encoding]::new($false))
}
Write-Output "Checked $($rows.Count) formation IDs and $($regional.Count) regional associations. $($c[1]) forms represented, $($c[5]) in Terrain, $($c[7]) with scoped independent checks."
