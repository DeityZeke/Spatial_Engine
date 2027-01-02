. (Join-Path $PSScriptRoot 'ObjectFrames.ps1')
function Send-StoneKey([int]$code){
    Send-MillKey $a $code
    Start-Sleep -Milliseconds 180
}
function Show-Stone($name){Save-MillView $a $name -Clean}
Send-MillKey $a 34 'Generation 3'
Send-StoneKey 86
Send-StoneKey 116
Start-Sleep -Milliseconds 800
Save-MillView $a panel
$number=49
foreach($name in 'library','gravel','boulders','outcrop','bank','sizes'){
    Send-StoneKey $number
    $number++
    Show-Stone $name
    if($Profile){Measure-ObjectFrames $name -Orbit}
}
if(!$Profile){
    foreach($size in 10,35,120,400,1300,3000,6000){
        Send-StoneKey 9
        Show-Stone "mm-$size"
    }
    Send-StoneKey 49
    Send-StoneKey 85
    foreach($name in 'crag','mossrock','marble','ironore','mudrock','quartz','basalt','redbed','pickaxe','pail','obsidian','flagstone'){
        Show-Stone $name
        Send-StoneKey 9
    }
    Send-StoneKey 51
    Send-StoneKey 187
    Send-StoneKey 118
    $file="$($a.dir)/Studio/stones.plan"
    if([IO.File]::ReadAllText($file).Trim() -ne 'STONES1 2 13 0 0 0'){throw 'Unexpected boulder variation'}
    $saved=(Get-FileHash $file).Hash
    Send-StoneKey 50
    Send-StoneKey 119
    Send-StoneKey 118
    if((Get-FileHash $file).Hash -ne $saved){throw 'Arrangement changed on reopen'}
    foreach($invalid in 'STONES1 5 12 0 0 0','STONES1 1 12 99 1 1','STONES1 1 0 2 1 0','STONES1 4 18 1 1 0 trailing'){
        [IO.File]::WriteAllText($file,$invalid)
        Send-StoneKey 119
        Send-StoneKey 118
        if((Get-FileHash $file).Hash -ne $saved){throw "Changed draft after $invalid"}
    }
    'Boulder seed 13 restored. Four invalid layouts retained the previous selection.'
    Show-Stone varied
    Send-StoneKey 32
    [SpatialMenuProbe]::Hold((Get-MillWindow $a),87,500)
    Show-Stone fly
}
Send-StoneKey 116
Show-Stone room
Send-StoneKey 86
