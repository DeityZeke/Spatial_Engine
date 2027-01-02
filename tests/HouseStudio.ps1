. (Join-Path $PSScriptRoot 'ObjectFrames.ps1')
function Send-HouseKey([int]$code){
    Send-MillKey $a $code
    Start-Sleep -Milliseconds 200
}
function Show-House($name){
    Save-MillView $a $name -Clean
    if($Profile){Measure-ObjectFrames $name -Orbit}
}
Send-MillKey $a 34 'Generation 3'
Send-HouseKey 86
Send-HouseKey 117
Start-Sleep -Milliseconds 650
Save-MillView $a panel
Show-House home
Send-HouseKey 85
foreach($name in 'cot','hutch','chest','hamper','linen','cushion','sack','chisel'){
    Send-HouseKey 36
    if(!$Profile -or $name -in 'cot','linen'){Show-House $name}
    if($name -eq 'linen'){
        foreach($surface in 'uniform','legacy'){
            Send-HouseKey 113
            Send-HouseKey 36
            Show-House "linen-$surface"
        }
        foreach($turn in 1..7){Send-HouseKey 113}
    }
    Send-HouseKey 9
}
Send-HouseKey 32
[SpatialMenuProbe]::Hold((Get-MillWindow $a),87,410)
Save-MillView $a near -Clean
Send-HouseKey 117
Save-MillView $a previous -Clean
Send-HouseKey 117
Send-HouseKey 13
Send-HouseKey 118
$file="$($a.dir)/Studio/porch.room"
$record=[IO.File]::ReadAllText($file)
if($record.Trim().Replace([string][char]13,'') -ne [IO.File]::ReadAllText("$Build/objects/home.plan").Trim().Replace([string][char]13,'')){throw 'Room mismatch'}
Send-HouseKey 78
Send-HouseKey 119
Send-HouseKey 118
if([IO.File]::ReadAllText($file) -ne $record){throw 'Household reload'}
Save-MillView $a reopened -Clean
Send-HouseKey 86
