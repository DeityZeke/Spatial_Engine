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
