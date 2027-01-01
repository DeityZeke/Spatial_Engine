# Invoked by RiverMills.ps1 -Objects -Mode Studio.
Send-MillKey $a 34 'Generation 3'
Save-MillView $a original
if($a.state.count -ne 4 -or $a.state.hit -ne 601){throw 'Wrong draft'}
Send-MillKey $a 45
[SpatialMenuProbe]::Click((Get-MillWindow $a),358,198)
foreach($k in 40,40,39,118){Send-MillKey $a $k}
Save-MillView $a adjusted
$path="$($a.dir)/Studio/workshop.plan"
if(!(Test-Path $path)){throw 'No saved draft'}
$line=Get-Content -LiteralPath $path -Tail 1
if($line -notmatch '^605 stool-mod\.mvx 3\.6\d* .* 1$'){throw "Unexpected duplicate $line"}
foreach($k in 46,119){Send-MillKey $a $k}
foreach($i in 1..4){Send-MillKey $a 9}
Send-MillKey $a 13 'Generation 4'
Save-MillView $a duplicate
if($a.state.count -ne 5 -or $a.state.hit -ne 605){throw 'Duplicate did not survive reload'}
Send-MillKey $a 117
Send-MillKey $a 46 'Result Cut object OK'
Save-MillView $a cut
if(!$a.state.cuts605 -or $a.state.cuts601 -or $a.state.cuts602){throw 'Shared edit'}
Send-MillKey $a 117
Send-MillKey $a 46
foreach($i in 1..3){Send-MillKey $a 9;Send-MillKey $a 46}
# Select a wide stove in place of #601. A quarter turn is required.
foreach($k in 40,37,13){Send-MillKey $a $k}
Save-MillView $a refused
if($a.state.count -ne 5 -or !$a.state.cuts605){throw 'Invalid placement replaced the running world'}
foreach($k in 40,40,39,39,39,39,39,40,39){Send-MillKey $a $k}
Send-MillKey $a 13 'Generation 5'
Save-MillView $a stove
if($a.state.count -ne 1 -or $a.state.hit -ne 601){throw 'Missing stove'}
Send-MillKey $a 117
Send-MillKey $a 46 'Result Cut object OK'
Save-MillView $a stoveCut
if(!$a.state.cuts601 -or !$a.state.held){throw 'No stove parcel'}
Send-MillKey $a 117
foreach($layout in 'compare','forms','c3i','workshop'){
    Send-MillKey $a 71 'Generation [0-9]+'
    Send-MillKey $a 117
    Send-MillKey $a 33 'Result Objects OK'
    $ids=switch($layout){
        compare {701..706}
        forms {711..715}
        default {601..604}
    }
    $first=$true
    foreach($id in $ids){
        if(!$first){Send-MillKey $a 34 'Result Objects OK'}
        Save-MillView $a "$layout-$id"
        if($a.state.hit -ne $id){throw "Missed $id"}
        if($layout -eq 'compare' -or $layout -eq 'forms'){
            Save-MillView $a "clean-$id" -Clean
        }
        $first=$false
    }
    if($layout -eq 'compare'){
        [SpatialMenuProbe]::Hold((Get-MillWindow $a),83,620)
        [SpatialMenuProbe]::Hold((Get-MillWindow $a),69,230)
        [SpatialMenuProbe]::Hold((Get-MillWindow $a),37,190)
        Save-MillView $a group -Clean
    }
    Send-MillKey $a 117
}
