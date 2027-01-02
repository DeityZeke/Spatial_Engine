. (Join-Path $PSScriptRoot 'ObjectFrames.ps1')
function Send-CrownKey([int]$code,[int]$count=1){
    for($i=0;$i -lt $count;$i++){
        Send-MillKey $a $code
        Start-Sleep -Milliseconds $(if($code -in 77,85,83,119,74,9,70,76){720}else{190})
    }
}
function Show-Crown($name){Save-MillView $a $name -Clean}
Send-MillKey $a 34 'Generation 3'
Send-CrownKey 86
Send-CrownKey 83
Start-Sleep -Milliseconds 850
Send-CrownKey 71
if($Camera){
    . (Join-Path $PSScriptRoot 'GardenCamera.ps1')
    return
}
if($Profile){
    foreach($label in 'prepared','direct','reference','sculpted','production','cleared'){
        if($label -eq 'direct'){Send-CrownKey 87}
        if($label -eq 'reference'){Send-CrownKey 71}
        if($label -in 'production','sculpted'){Send-CrownKey 77}
        if($label -eq 'cleared'){Send-CrownKey 78;Send-CrownKey 67}
        Show-Crown $label
        Measure-ObjectFrames $label -Orbit
        Send-CrownKey 67 6
        Measure-ObjectFrames "$label-2" -Orbit
        Send-CrownKey 67 6
    }
    Send-CrownKey 49
    Send-CrownKey 187
    Send-CrownKey 70
    Send-CrownKey 71
    Send-CrownKey 87
    foreach($label in 'preparedTip','directTip','referenceTip'){
        Send-CrownKey 84 2
        Show-Crown $label
        Measure-ObjectFrames $label -Orbit
        Send-CrownKey 84
        if($label -eq 'preparedTip'){Send-CrownKey 87}else{Send-CrownKey 71}
    }
    # Repeat in reverse order to distinguish a view change from process
    # growth over the lifetime of the test.
    Send-CrownKey 71
    foreach($label in 'referenceTip-2','directTip-2','preparedTip-2'){
        Send-CrownKey 84 2
        Measure-ObjectFrames $label -Orbit
        Send-CrownKey 84
        if($label -eq 'referenceTip-2'){Send-CrownKey 71}else{Send-CrownKey 87}
    }
    Send-CrownKey 86
    return
}
Save-MillView $a panel
Show-Crown stand
Send-CrownKey 76
Show-Crown branch
Send-CrownKey 87
Show-Crown native
Send-CrownKey 74
Show-Crown bare
Send-CrownKey 81
Show-Crown hidden
Send-CrownKey 81
Send-CrownKey 74
Send-CrownKey 87
Send-CrownKey 70
Send-CrownKey 85
foreach($species in 'oak','pine','birch'){
    foreach($yaw in 0,30,60){
        if($yaw){Send-CrownKey 82 2}
        $prefix="$species-$yaw"
        Show-Crown "$prefix-prepared"
        if(!$yaw){
            Send-CrownKey 84 2
            Show-Crown "$species-tip"
            Send-CrownKey 87
            Show-Crown "$species-close"
            Send-CrownKey 84
        }else{Send-CrownKey 87}
        Show-Crown "$prefix-direct"
        Send-CrownKey 87
        Send-CrownKey 74
        Show-Crown "$prefix-bare"
        Send-CrownKey 74
        Send-CrownKey 71
        Show-Crown "$prefix-reference"
        Send-CrownKey 74
        Show-Crown "$prefix-wood"
        Send-CrownKey 77
        Send-CrownKey 74
        Show-Crown "$prefix-trunk"
        Send-CrownKey 77
        Show-Crown "$prefix-production"
        Send-CrownKey 70
        Send-CrownKey 71
    }
    Send-CrownKey 9
}
Send-CrownKey 9 7
Send-CrownKey 219 5
Show-Crown thin
for($i=0;$i -lt 6;$i++){Send-CrownKey 69;Send-CrownKey 221}
Send-CrownKey 118
$file="$($a.dir)/Studio/garden.flora"
if((Get-Content $file -First 1) -notmatch '^GARDEN3 2 1 50 3 115 105 45 10 110 '){throw 'Missing controls'}
$hash=(Get-FileHash $file).Hash
Send-CrownKey 78
Send-CrownKey 119
Send-CrownKey 118
if((Get-FileHash $file).Hash -ne $hash){throw 'Changed crown recipe'}
Send-CrownKey 66
Send-CrownKey 78
Send-CrownKey 49
Send-CrownKey 36
Send-CrownKey 84
Send-CrownKey 191
Save-MillView $a dishPanel
Send-CrownKey 67 3
Send-CrownKey 118
if(!(Select-String -LiteralPath "$($a.dir)/Studio/porch.room" -Pattern 'dish.mvx')){throw 'Missing dish'}
Show-Crown dish
Send-CrownKey 86
