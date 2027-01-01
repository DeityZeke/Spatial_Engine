# Use the first B layout in the isolated threshold package.
Send-MillKey $a 34 'Generation 3'
Send-MillKey $a 66 'Generation [0-9]+'
Send-MillKey $a 117
Send-MillKey $a 33 'Result Objects OK'
Save-MillView $a 'before' -Clean
if($a.state.hit -ne 761){throw 'Missed landing'}
Send-MillKey $a 35 'Result Drop object OK'
Start-Sleep -Milliseconds 800
Send-MillKey $a 33 'Result Objects OK'
Save-MillView $a 'landing' -Clean
if($a.state.hit -ne 761){throw 'Lost landing'}
[SpatialMenuProbe]::Hold((Get-MillWindow $a),87,420)
Save-MillView $a 'threshold' -Clean
