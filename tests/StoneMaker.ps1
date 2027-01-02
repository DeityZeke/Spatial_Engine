# Maker brush, paint, seed, XYZ, supporting planes, bevel, roughness,
# fracture and lower-wall sanding. Each starts with the stone palette.
if($item -eq 'pail'){
    $rings=@('12/0','13/0','13/11')
    foreach($n in 3..30){
        $r=13+[math]::Floor($n/10)
        $rings+="$r/$($r-2)"
    }
    New-TurnedForm ($rings -join ' ') 16 30 4 17
    Select-MakerProfile 0
    Invoke-MakerButton 9
    Select-MakerMaterial 18
    foreach($x in -11,-5,1,7){Set-MakerBrush 1 30 32 $x 0 -16}
    Invoke-MakerButton 8
    foreach($y in 2,3,22,23,29){Paint-Course 16 $y 4}
    foreach($x in -18,15){
        Select-MakerMaterial 4
        Set-MakerBrush 3 7 4 $x 23 -2
        Select-MakerMaterial 11
        Set-MakerBrush 5 2 2 ($x-1) 25 -1
    }
    Select-MakerMaterial 5
    Select-MakerProfile 15
    Set-MakerWall 2
    Set-MakerBrush 36 18 2 -18 30 -1
    Select-MakerProfile 0
    Select-MakerMaterial 18
    Set-MakerBrush 10 4 4 -5 45 -2
    Set-MakerLook 1 0 30 1
    Set-PaintField 17 1 58 1
    Set-PaintField 18 1 54 1
    return
}
if($item -eq 'pickaxe'){
    Select-MakerMaterial 18
    Select-MakerProfile 13
    Set-MakerBrush 6 79 6 -3 0 -3
    Select-MakerMaterial 11
    Set-MakerBrush 8 2 8 -4 3 -4
    Set-MakerBrush 8 2 8 -4 64 -4
    Select-MakerMaterial 4
    Set-MakerBrush 10 10 10 -5 66 -5
    Select-MakerProfile 15
    Set-MakerWall 5
    Set-MakerBrush 52 26 4 -26 49 -2
    Select-MakerProfile 0
    Invoke-MakerButton 10
    foreach($x in -26,15){Set-MakerBrush 11 11 4 $x 49 -2}
    Invoke-MakerButton 9
    Select-MakerMaterial 7
    foreach($x in -26,15){Set-MakerBrush 11 3 4 $x 60 -2}
    Invoke-MakerButton 8
    Select-MakerMaterial 11
    Set-MakerBrush 2 3 2 -1 69 -6
    Set-MakerLook 1 0 28 1
    Set-PaintField 18 1 56 1
    return
}
$stone=switch($item){
    crag      {30,1,893,54,39,46,8,34,82,85,0}
    basalt    {35,2,106,34,79,34,6,46,38,6,0}
    mossrock  {34,3,52,46,33,46,10,48,85,31,64}
    redbed    {32,4,342,64,28,48,8,58,73,83,0}
    flagstone {32,5,813,57,11,39,6,38,81,37,0}
    obsidian  {30,6,367,37,47,32,5,88,77,24,0}
    marble    {31,7,181,40,28,40,11,55,64,18,80}
    quartz    {33,8,748,22,14,22,13,28,49,0,100}
    mudrock   {32,9,56,47,21,40,9,76,69,71,0}
    ironore   {30,10,79,39,28,40,6,43,94,93,0}
    default {$null}
}
if(!$stone){. (Join-Path $PSScriptRoot 'HouseMaker.ps1');return}
Invoke-MakerButton 83
if($item -eq 'quartz'){Select-MakerProfile 1 24}
Select-MakerProfile $stone[0]
Select-MakerMaterial $stone[1]
Set-PartField 116 $stone[2]
foreach($i in 0..4){Set-PartField (118+$i) $stone[6+$i]}
Set-MakerBrush $stone[3] $stone[4] $stone[5] 0 0 0 -Preview
Show-Stamp "$item-cut"
if($item -in 'redbed','mudrock'){
    Select-MakerProfile 0
    Invoke-MakerButton 9
    Select-MakerMaterial $(if($item -eq 'redbed'){12}else{11})
    Set-MakerBrush $stone[3] 1 $stone[5] 0 6 0
}
