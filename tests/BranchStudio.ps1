. (Join-Path $PSScriptRoot 'ObjectFrames.ps1')
function Send-BranchKey([int]$code,[int]$count=1){
    $win=Get-MillWindow $a
    for($i=0;$i -lt $count;$i++){
        [SpatialMenuProbe]::Key($win,$code)
        Start-Sleep -Milliseconds $(if($code -in 77,85,80,119,74,187,189,9,70,76,89){690}else{95})
    }
}
function Show-Branch($name){
    Save-MillView $a $name -Clean
}
Send-MillKey $a 34 'Generation 3'
Send-BranchKey 86
if($Recall){
    Send-BranchKey 83
    Start-Sleep -Milliseconds 1200
    Save-MillView $a opened
    Send-BranchKey 118
    Send-BranchKey 66
    Send-BranchKey 118
    foreach($pair in @(@('porch.room','canopy.plan'),@('garden.flora','attached.plan'))){
        $saved=Get-Content -LiteralPath "$($a.dir)/Studio/$($pair[0])"
        $expected=Get-Content -LiteralPath "$Build/objects/$($pair[1])"
        if(($saved -join "`n") -cne ($expected -join "`n")){throw "Different layout $($pair[1])"}
    }
    Send-BranchKey 66
    Send-BranchKey 85
    Send-BranchKey 84 2
    foreach($label in 'fine','sampled'){
        Show-Branch "$label-tip"
        Send-BranchKey 74
        Show-Branch "$label-tip-bare"
        Send-BranchKey 84
        Send-BranchKey 67
        Show-Branch "$label-upper"
        if($label -eq 'fine'){Send-BranchKey 77;Send-BranchKey 84 2}
    }
    Send-BranchKey 86
    return
}
Send-BranchKey 80
Start-Sleep -Milliseconds 800
if($Profile){
    Send-BranchKey 67
    foreach($label in 'sculpted','production','analytic','hybrid','cleared'){
        if($label -eq 'hybrid'){Send-BranchKey 70}
        if($label -eq 'cleared'){Send-BranchKey 78;Send-BranchKey 67}
        Show-Branch $label
        Measure-ObjectFrames $label -Orbit
        Send-BranchKey 67 6
        Measure-ObjectFrames "$label-2" -Orbit
        Send-BranchKey 67 6
        if($label -in 'sculpted','production'){Send-BranchKey 77}
    }
    Send-BranchKey 49
    Send-BranchKey 187
    Send-BranchKey 84 2
    Show-Branch spray
    Measure-ObjectFrames spray -Orbit
    Send-BranchKey 84
    Send-BranchKey 67 5
    Show-Branch oneOak
    Measure-ObjectFrames oneOak -Orbit
    Send-BranchKey 67 6
    Send-BranchKey 45
    Show-Branch twoOaks
    Measure-ObjectFrames twoOaks -Orbit
    Send-BranchKey 67 6
    Send-BranchKey 187
    Show-Branch twoSeeds
    Measure-ObjectFrames twoSeeds -Orbit
    Send-BranchKey 46
    Send-BranchKey 76
    Show-Branch single
    Measure-ObjectFrames branch -Orbit
    Send-BranchKey 67 6
    Send-BranchKey 74
    Measure-ObjectFrames bare -Orbit
    Send-BranchKey 67 6
    Send-BranchKey 89
    Measure-ObjectFrames leaf -Orbit
    Send-BranchKey 76
    Send-BranchKey 85
    Send-BranchKey 45 9
    Send-BranchKey 67 4
    Show-Branch ten
    Measure-ObjectFrames ten -Orbit
    Send-BranchKey 67 6
    Send-BranchKey 187
    Measure-ObjectFrames mixed -Orbit
    Send-BranchKey 86
    return
}
Send-BranchKey 66
Send-BranchKey 9 2
Send-BranchKey 73
Send-BranchKey 67 3
Show-Branch shelf
[SpatialMenuProbe]::Hold((Get-MillWindow $a),68,850)
Show-Branch shelf-front
Send-BranchKey 67 5
Send-BranchKey 9 4
Send-BranchKey 219
Show-Branch bottle
Send-BranchKey 9 6
Send-BranchKey 221
Show-Branch tack
Send-BranchKey 118
Send-BranchKey 119
$plantsFile="$($a.dir)/Studio/garden.flora"
$roomFile="$($a.dir)/Studio/porch.room"
$layoutLines=Get-Content $roomFile
if($layoutLines[3] -notmatch 'shelf.mvx' -or $layoutLines[7] -notmatch 'bottle.mvx' -or $layoutLines[13] -notmatch 'tack.mvx'){throw "Workshop changes missing $layoutLines"}
Show-Branch furniture
Send-BranchKey 66
Send-BranchKey 70
Send-BranchKey 118
Copy-Item $plantsFile "$($a.dir)/attached.plan"
Send-BranchKey 119
Save-MillView $a tools
Show-Branch workshop
Send-BranchKey 67
Show-Branch stand
Send-BranchKey 76
Send-BranchKey 73 3
Save-MillView $a panel
Show-Branch branch
Send-BranchKey 74
Show-Branch bare
Send-BranchKey 74
Send-BranchKey 81
Show-Branch hidden
Send-BranchKey 81
Send-BranchKey 67
Show-Branch below
Send-BranchKey 67
Show-Branch above
Send-BranchKey 67 2
Show-Branch distance
Send-BranchKey 187
Send-BranchKey 80 2
Send-BranchKey 118
$hash=(Get-FileHash $plantsFile).Hash
Send-BranchKey 78
Send-BranchKey 119
Send-BranchKey 118
if((Get-FileHash $plantsFile).Hash -ne $hash){throw 'Failed branch recall'}
Show-Branch alternate
Send-BranchKey 189
Send-BranchKey 89
Send-BranchKey 80 4
foreach($label in 'lobed','serrate','quill','cupped','rush'){
    Send-BranchKey 80
    Show-Branch $label
    if($label -eq 'lobed'){
        Send-BranchKey 69
        Show-Branch sampled
        Send-BranchKey 69
        Send-BranchKey 113
        Show-Branch uniform
        Send-BranchKey 113 8
    }
}
Send-BranchKey 80
Send-BranchKey 70
Send-BranchKey 85
foreach($name in 'oak','pine','birch'){
    Show-Branch "$name-f"
    Send-BranchKey 74
    Show-Branch "$name-bare"
    Send-BranchKey 74
    Send-BranchKey 84
    Show-Branch "$name-trunk"
    Send-BranchKey 84
    Show-Branch "$name-spray"
    Send-BranchKey 84
    Send-BranchKey 77
    Show-Branch "$name-e"
    Send-BranchKey 74
    Show-Branch "$name-e-bare"
    Send-BranchKey 77
    Show-Branch "$name-production"
    Send-BranchKey 77
    Show-Branch "$name-d"
    Send-BranchKey 70
    Send-BranchKey 9
}
Show-Branch daisy
Send-BranchKey 77
Show-Branch daisy-old
Send-BranchKey 70
foreach($name in 'poppy','grass','copy','reed','weed','hazel'){
    Send-BranchKey 9
    Show-Branch $name
}
Send-BranchKey 86
