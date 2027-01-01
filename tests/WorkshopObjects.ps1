# Invoked by RiverMills.ps1 -Objects. Use the same input, traces and host lifecycle.
function Measure-ObjectFrames([string]$condition) {
    Send-MillKey $a 114
    foreach($key in 37,39,39,37,37,39,39,37) {
        [SpatialMenuProbe]::Hold((Get-MillWindow $a),$key,350)
    }
    $old=@(Get-ChildItem -LiteralPath $Build -Filter 'profile-*.csv').Count
    Send-MillKey $a 115
    Start-Sleep -Milliseconds 500
    $files=@(Get-ChildItem -LiteralPath $Build -Filter 'profile-*.csv' | Sort-Object LastWriteTime)
    if($files.Count -ne $old+1){throw 'Missing frame profile'}
    Copy-Item -LiteralPath $files[-1].FullName -Destination "$($a.dir)/$condition.csv"
    Send-MillKey $a 114
}
Send-MillKey $a 121 'World Laboratory'
$menu=Get-MillWindow $a SpatialFrontEnd
foreach($k in 36,13){[SpatialMenuProbe]::Key($menu,$k)}
Wait-MillEvent $a 'Riverlands'
foreach($k in 35,38,38,38,13){[SpatialMenuProbe]::Key($menu,$k)}
Wait-MillEvent $a 'Result Objects OK'
Save-MillView $a original
$base=$a.state
if($base.hit -ne 601 -or $base.id601 -ne $base.id602){throw 'Invalid instance target'}
if($paired){
    Send-MillKey $b 33 'Result Objects OK'
    Save-MillView $b original
}
if($Profile){Measure-ObjectFrames original;Send-MillKey $a 33 'Result Objects OK'}
Send-MillKey $a 46 'Result Cut object OK'
Save-MillView $a cut
$cut=$a.state
if(!$cut.held -or $cut.cuts601 -ne 1 -or $cut.id602 -ne $base.id602 -or
   [Math]::Abs($cut.id601+$cut.parcelMg-$base.id601) -gt 1){throw 'Bad transfer'}
if($Profile){Measure-ObjectFrames cut;Send-MillKey $a 33 'Result Objects OK'}
if($paired){
    Save-MillView $b edited
    if($b.state.held -or $b.state.id601 -ne $cut.id601){throw 'Stale peer'}
    Exit-MillViewer $b
    $b=Start-MillViewer returning --connect
    Send-MillKey $b 33 'Result Objects OK'
    Save-MillView $b rejoined
    if($b.state.id601 -ne $cut.id601 -or $b.state.id602 -ne $base.id602){throw 'Stale rejoin'}
}
foreach($id in 602,603,604){
    Send-MillKey $a 34 'Result Objects OK'
    Save-MillView $a "item-$id"
    if($a.state.hit -ne $id){throw "Incorrect aim for $id"}
    if($Profile -and $id -eq 603){
        Measure-ObjectFrames mug
        Send-MillKey $a 33 'Result Objects OK'
        foreach($step in 1..2){Send-MillKey $a 34 'Result Objects OK'}
    }
}
Send-MillKey $a 53 'Result Workshop OK'
Send-MillKey $a 36 'Result Deposit parcel OK'
Save-MillView $a rack
if($a.state.rackMg -ne $cut.parcelMg -or $a.state.held){throw 'Wrong deposited mass'}
Send-MillKey $a 33 'Result Objects OK'
Send-MillKey $a 35 'Result Drop object OK'
Start-Sleep -Milliseconds 910
Send-MillKey $a 33 'Result Objects OK'
Save-MillView $a settled
if(!$a.state.ticks601 -or $a.state.ticks602){throw 'Bad fall'}
Send-MillKey $a 116 'Result Save OK'
Send-MillKey $a 120 'Generation 2'
$viewers=@($a)
if($paired){Wait-MillEvent $b 'Generation 2';$viewers+=$b}
foreach($v in $viewers){
    Send-MillKey $v 33 'Result Objects OK'
    Save-MillView $v restored
    if(!$v.state.ticks601 -or $v.state.rackMg -ne $cut.parcelMg -or $v.state.id601 -ne $cut.id601){throw 'Lost object on restore'}
}
foreach($i in 1..2){Send-MillKey $a 34 'Result Objects OK'}
Send-MillKey $a 46 'Result Cut object OK'
Save-MillView $a mugCut
if(!$a.state.cuts603 -or !$a.state.held -or $a.state.source -ne 603 -or
   [Math]::Abs($a.state.id603+$a.state.parcelMg-$base.id603) -gt 1){throw 'Incorrect ceramic parcel'}
Send-MillKey $a 53 'Result Workshop OK'
Send-MillKey $a 36 'Result Deposit parcel OK'
