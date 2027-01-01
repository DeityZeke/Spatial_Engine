. (Join-Path $PSScriptRoot 'ObjectFrames.ps1')
function Use-OrchardKey([int]$code,[int]$count=1){
    $win=Get-MillWindow $a
    for($i=0;$i -lt $count;$i++){
        [SpatialMenuProbe]::Key($win,$code)
        Start-Sleep -Milliseconds $(if($code -in 77,85,80,119,74,187,189,9){750}else{70})
    }
}
function Show-Orchard([string]$label,[switch]$Measure){
    Save-MillView $a $label -Clean
    if($Profile -and $Measure){Measure-ObjectFrames $label -Orbit;Use-OrchardKey 67 6}
}
function Test-OrchardFiles {
    foreach($pair in @(@("garden.flora","orchard.plan"),@("porch.room","pottery.plan"))){
        $saved=Get-Content -LiteralPath "$($a.dir)/Studio/$($pair[0])"
        $expected=Get-Content -LiteralPath "$Build/objects/$($pair[1])"
        if(($saved -join "`n") -cne ($expected -join "`n")){throw "Different layout $($pair[1])"}
    }
}
Send-MillKey $a 34 'Generation 3'
Use-OrchardKey 86
if($Recall){
    Use-OrchardKey 80
    Start-Sleep -Milliseconds 700
    Save-MillView $a opened
    Use-OrchardKey 118
    Use-OrchardKey 66
    Use-OrchardKey 118
    Use-OrchardKey 66
    Test-OrchardFiles
    foreach($name in 'sculpted','production','analytic','cleared'){
        if($name -eq 'cleared'){Use-OrchardKey 78}
        Show-Orchard "$name-porch" -Measure
        Use-OrchardKey 67
        Show-Orchard $name -Measure
        if($Profile){Show-Orchard "$($name)2" -Measure}
        Use-OrchardKey 67 5
        if($name -in 'sculpted','production'){Use-OrchardKey 77}
    }
    Use-OrchardKey 119
    Start-Sleep -Milliseconds 650
    Show-Orchard recalled
    Use-OrchardKey 86
    return
}
Use-OrchardKey 71
Use-OrchardKey 66
Use-OrchardKey 9 2
Use-OrchardKey 77
Use-OrchardKey 67 3
Show-Orchard bench
Use-OrchardKey 9 7
Show-Orchard potted
Use-OrchardKey 9
Show-Orchard urn
foreach($pair in @(@(90,-6,29,'porcelain'),@(88,1,33,'pinched'),@(85,7,29,'cultivator'))){
    Use-OrchardKey 36
    Use-OrchardKey $(if($pair[1] -lt 0){38}else{40}) ([math]::Abs($pair[1]))
    Use-OrchardKey 39 $pair[2]
    Use-OrchardKey $pair[0]
    if($pair[3] -eq 'cultivator'){Use-OrchardKey 82}
    Show-Orchard $pair[3]
}
Use-OrchardKey 118
$saved=Get-Content "$($a.dir)/Studio/porch.room"
$saved
if($saved[0] -ne 'ROOM1 16' -or $saved[15] -notmatch 'pinched.mvx'){throw 'Missing ceramic or furniture'}
Use-OrchardKey 119
Save-MillView $a furniture
Use-OrchardKey 66
Use-OrchardKey 67
Show-Orchard analytic -Measure
if($Profile){Show-Orchard analytic2 -Measure}
Use-OrchardKey 75
Show-Orchard sculpted -Measure
if($Profile){Show-Orchard sculpted2 -Measure}
Use-OrchardKey 77
Show-Orchard production -Measure
if($Profile){Show-Orchard production2 -Measure}
Use-OrchardKey 77 2
Use-OrchardKey 67
Use-OrchardKey 85
foreach($name in 'oak','pine','birch'){
    Show-Orchard "$name-new" -Measure
    Use-OrchardKey 84
    Show-Orchard "$name-bark"
    if($name -eq 'oak'){
        Use-OrchardKey 113
        Show-Orchard uniform
        Use-OrchardKey 113 8
    }
    Use-OrchardKey 84
    Show-Orchard "$name-spray"
    if($Profile -and $name -eq 'oak'){Measure-ObjectFrames spray -Orbit}
    Use-OrchardKey 84
    Use-OrchardKey 77
    Show-Orchard "$name-old" -Measure
    Use-OrchardKey 77
    Show-Orchard "$name-g1d" -Measure
    Use-OrchardKey 77
    if($name -eq 'oak'){
        Use-OrchardKey 74
        Use-OrchardKey 73 2
        Save-MillView $a framework
        Use-OrchardKey 74
        Use-OrchardKey 187
        Show-Orchard reseed
        Use-OrchardKey 189
        Use-OrchardKey 80 2
        Use-OrchardKey 84 2
        Save-MillView $a alternative
        Use-OrchardKey 84
        Use-OrchardKey 80 2
    }
    Use-OrchardKey 9
}
Show-Orchard daisy
Use-OrchardKey 77 2
Show-Orchard daisyG1d
Use-OrchardKey 77
foreach($name in 'poppy','grass','copy','reed','weed','hazel'){
    Use-OrchardKey 9
    Show-Orchard $name
}
Use-OrchardKey 85
Use-OrchardKey 118
Test-OrchardFiles
Use-OrchardKey 78
Use-OrchardKey 67
Show-Orchard cleared -Measure
if($Profile){Show-Orchard cleared2 -Measure}
Use-OrchardKey 119
Start-Sleep -Milliseconds 550
Show-Orchard sample -Measure
Use-OrchardKey 67 4
Show-Orchard flowers -Measure
Use-OrchardKey 86
