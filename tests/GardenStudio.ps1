# Compose using the porch as a starting layout, then author a garden in
# the existing Studio. Both F7 files are outputs of the running game.
. (Join-Path $PSScriptRoot 'ObjectFrames.ps1')
function Use-GardenKey([int]$code,[int]$count=1){
    $win=Get-MillWindow $a
    for($i=0;$i -lt $count;$i++){[SpatialMenuProbe]::Key($win,$code);Start-Sleep -Milliseconds 60}
}
Send-MillKey $a 34 'Generation 3'
Use-GardenKey 86
Use-GardenKey 71
Save-MillView $a example -Clean
Use-GardenKey 78
Use-GardenKey 66
Use-GardenKey 79
Use-GardenKey 9
Use-GardenKey 81
Use-GardenKey 67 3
Save-MillView $a chair -Clean
Use-GardenKey 9 4
Use-GardenKey 89
Save-MillView $a caddy -Clean
Use-GardenKey 9
Use-GardenKey 187 11
Use-GardenKey 13
Save-MillView $a shale -Clean
Use-GardenKey 9
Use-GardenKey 187 11
Use-GardenKey 13
Save-MillView $a spire -Clean
Use-GardenKey 9
Use-GardenKey 40 3
Use-GardenKey 87
Save-MillView $a crate -Clean
Use-GardenKey 36
Use-GardenKey 40 8
Use-GardenKey 37 19
Use-GardenKey 69
Save-MillView $a mallet -Clean
Use-GardenKey 36
Use-GardenKey 40 6
Use-GardenKey 37 33
Use-GardenKey 187 4
Use-GardenKey 13
Save-MillView $a cobble -Clean
Use-GardenKey 118
Save-MillView $a furniture
Get-Content "$($a.dir)/Studio/porch.room"
Use-GardenKey 119
Use-GardenKey 66
Use-GardenKey 78
Use-GardenKey 49
Use-GardenKey 67 2
Save-MillView $a oakA -Clean
Use-GardenKey 187
Save-MillView $a oakB -Clean
Use-GardenKey 74
Save-MillView $a limbs
Use-GardenKey 74
Use-GardenKey 67
Use-GardenKey 73 5
Save-MillView $a canopy
Use-GardenKey 67 5
foreach($n in 2..9){
    Use-GardenKey (48+$n)
    if($n -eq 4){Use-GardenKey 82;Use-GardenKey 88}
    if($n -eq 6){Use-GardenKey 45;Use-GardenKey 82}
    Save-MillView $a "plant$n" -Clean
}
Use-GardenKey 118
Save-MillView $a draft
Get-Content "$($a.dir)/Studio/garden.flora"
foreach($pair in @(@("garden.flora","leaves.plan"),@("porch.room","garden.plan"))){
    $saved=Get-Content -LiteralPath "$($a.dir)/Studio/$($pair[0])"
    $expected=Get-Content -LiteralPath "$Build/objects/$($pair[1])"
    if(($saved -join "`n") -cne ($expected -join "`n")){throw "Different scene $($pair[1])"}
}
Use-GardenKey 78
Use-GardenKey 119
Save-MillView $a sample -Clean
Use-GardenKey 67
Save-MillView $a stand -Clean
if($Profile){Measure-ObjectFrames 'stand' -Orbit;Use-GardenKey 67 6}
Use-GardenKey 67
foreach($name in 'oak','pine','birch'){
    Save-MillView $a $name -Clean
    if($Profile){Measure-ObjectFrames $name -Orbit;Use-GardenKey 67 6}
    Use-GardenKey 67 3
    Save-MillView $a "old-$name" -Clean
    if($Profile){Measure-ObjectFrames "old-$name" -Orbit}
    Use-GardenKey 67 3
    Use-GardenKey 9
}
Use-GardenKey 67 2
Save-MillView $a bed -Clean
if($Profile){
    Measure-ObjectFrames 'bed' -Orbit
    Use-GardenKey 78
    Use-GardenKey 67
    Save-MillView $a empty -Clean
    Measure-ObjectFrames 'empty' -Orbit
    Use-GardenKey 119
}
Use-GardenKey 86
