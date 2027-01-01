# Entire composition uses the graphical Studio. Read back the actual F7 file.
. (Join-Path $PSScriptRoot 'ObjectFrames.ps1')
function Send-RoomKey([int]$code,[int]$count=1){
    $win=Get-MillWindow $a
    for($i=0;$i -lt $count;$i++){[SpatialMenuProbe]::Key($win,$code);Start-Sleep -Milliseconds 24}
}
function Add-RoomPiece([int]$asset,[int]$x,[int]$z,[switch]$Top) {
    Send-RoomKey 36
    if($x){Send-RoomKey $(if($x -lt 0){38}else{40}) ([Math]::Abs($x))}
    if($z){Send-RoomKey $(if($z -lt 0){37}else{39}) ([Math]::Abs($z))}
    if($Top){Send-RoomKey 84}
    Send-RoomKey (48+$asset)
}
Send-MillKey $a 34 'Generation 3'
Send-RoomKey 86
Send-RoomKey 78
Add-RoomPiece 1 0 0
Add-RoomPiece 2 0 -13
Send-RoomKey 45
Send-RoomKey 39 26
Send-RoomKey 13
Save-MillView $a chairs
Add-RoomPiece 3 0 -2 -Top
Add-RoomPiece 4 -2 3 -Top
Add-RoomPiece 5 2 3 -Top
Send-RoomKey 82
Add-RoomPiece 8 -6 -24
Add-RoomPiece 9 -7 -32
Add-RoomPiece 7 1 -27
Add-RoomPiece 6 3 22
Add-RoomPiece 0 -2 24
Send-RoomKey 118
Save-MillView $a placed
$path="$($a.dir)/Studio/porch.room"
$rows=Get-Content -LiteralPath $path
$rows
if($rows[0] -ne 'ROOM1 11'){throw 'Incomplete room'}
$expected=Get-Content -LiteralPath "$Build/objects/porch.plan"
if(($rows -join "`n") -cne ($expected -join "`n")){throw 'Room differs from packaged composition'}
Send-RoomKey 78
Send-RoomKey 119
Save-MillView $a daylight -Clean
Send-RoomKey 67
Save-MillView $a elevated -Clean
Send-RoomKey 67
Save-MillView $a table -Clean
Send-RoomKey 74
Save-MillView $a daylit -Clean
Send-RoomKey 76
Save-MillView $a dusk -Clean
if($Profile){Measure-ObjectFrames 'lit' -Orbit;Send-RoomKey 67 5}
Send-RoomKey 74
Save-MillView $a unlit -Clean
if($Profile){Measure-ObjectFrames 'dark' -Orbit}
Send-RoomKey 9 4
Send-RoomKey 67
Save-MillView $a wick -Clean
Send-RoomKey 74
foreach($i in 1..4){Save-MillView $a "fire-$i" -Clean}
Send-RoomKey 40
Save-MillView $a moved -Clean
Send-RoomKey 74
Send-RoomKey 76
Send-RoomKey 9 10
Save-MillView $a vessel -Clean
Send-RoomKey 189
Send-RoomKey 13
Save-MillView $a original -Clean
Send-RoomKey 51
Send-RoomKey 9 5
Save-MillView $a garden -Clean
Send-RoomKey 9
Save-MillView $a plant -Clean
Send-RoomKey 9
Save-MillView $a vase -Clean
Send-RoomKey 9 7
Save-MillView $a rock -Clean
Send-RoomKey 9 4
Save-MillView $a timber -Clean
Send-RoomKey 119
Send-RoomKey 67 2
foreach($i in 0..8){
    if($i){Send-RoomKey 113}
    Save-MillView $a "look-$i" -Clean
    if($Profile){Measure-ObjectFrames "look-$i" -Orbit;Send-RoomKey 67 5}
}
Send-RoomKey 113
Send-RoomKey 67 2
Save-MillView $a field -Clean
if($Profile){Measure-ObjectFrames 'field' -Orbit;Send-RoomKey 67 5}
Send-RoomKey 75
Save-MillView $a tile -Clean
if($Profile){Measure-ObjectFrames 'tile' -Orbit;Send-RoomKey 67 5}
Send-RoomKey 75
Send-RoomKey 119
Send-RoomKey 67 3
Send-RoomKey 9 8
Send-RoomKey 40 4
Send-RoomKey 187
Send-RoomKey 13
foreach($i in 0..8){
    if($i){Send-RoomKey 113}
    Save-MillView $a "grain-$i" -Clean
}
Send-RoomKey 113
Send-RoomKey 86
