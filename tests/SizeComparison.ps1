param([string]$Build='build-unified',[switch]$Network,[switch]$Traditional,[switch]$Motion,[switch]$Objects,[switch]$Profile)
$ErrorActionPreference="Stop"
. "$PSScriptRoot/DesktopProbe.ps1"
$build=(Resolve-Path -LiteralPath $Build).Path
$folder=New-Item -ItemType Directory -Path (Join-Path $Build ("sizes-"+[guid]::NewGuid().ToString("N")))
Write-Host "Captures in $folder"
$env:ASLW_CAPTURE_DIR=$env:ASLW_SAVE_DIR=$env:SPATIAL_SAVE_DIR=$folder.FullName
$env:ASLW_UI_TRACE='1'
if($Motion){$env:ASLW_MOTION_TRACE='1'}
function Measure-ComparisonWalk([int]$direction) {
    # Compare both camera paths on the same draws, after key-down latency.
    $frames=@(Get-Content "$folder/play.log" | ForEach-Object {
        if($_ -match "^Motion (\d+) $direction (-?\d+) (-?\d+)$"){
            [pscustomobject]@{Time=[long]$Matches[1];Raw=[int]$Matches[2];View=[int]$Matches[3]}
        }
    })
    if($frames.Count -lt 12){throw 'Not enough walking frames'}
    $raw=0;$smooth=0;$steps=0;$distance=0;$rates=@()
    for($i=1;$i -lt $frames.Count;$i++){
        $a=$frames[$i-1];$b=$frames[$i]
        if($a.Time-$frames[0].Time -lt 200000){continue}
        if($steps -eq 0){$start=$a.Time}
        $steps++
        if($a.Raw -ne $b.Raw){$raw++}
        $d=($b.View-$a.View)*$direction
        if($d -lt 0){throw 'Camera reversed during held input'}
        if($d -gt 0){$smooth++}
        $rates+=$d/($b.Time-$a.Time)
        $distance+=$d
    }
    if(!$steps){throw 'No steady movement'}
    $seconds=($frames[-1].Time-$start)/1e6
    $speed=[Math]::Round($distance/1e6/$seconds,3)
    $peak=[Math]::Round(($rates | Measure-Object -Maximum).Maximum,3)
    Write-Host "Direction $direction over $seconds s, $steps frame intervals, raw changes $raw, displayed changes $smooth, $speed m/s, peak $peak m/s"
    if($speed -lt 2.1 -or $speed -gt 2.7 -or $peak -gt 2.7 -or $smooth -lt .9*$steps){throw 'Uneven walk'}
}
function Wait-ComparisonEvent([string]$query) {
    $end=[datetime]::UtcNow.AddSeconds(35)
    do{
        $log=@(Get-Content "$folder/play.log")
        while($script:offset -lt $log.Count){
            $msg=$log[$script:offset++]
            if($msg -match $query){return}
            if($msg -match 'Session ended|UI Result .+ (Failed|Invalid input|Old world or view)'){throw $msg}
        }
        if($game.HasExited){throw 'Game stopped'}
        Start-Sleep -Milliseconds 45
    }while([datetime]::UtcNow -lt $end)
    throw "Timeout $query"
}
function Save-ComparisonFrame([string]$name){
    Start-Sleep -Milliseconds 200
    [SpatialMenuProbe]::Key($win,123)
    Wait-ComparisonEvent 'UI Captured'
    $file=Get-ChildItem -LiteralPath $folder -Filter 'capture-*.ppm'
    Rename-Item -LiteralPath $file.FullName -NewName "$name.ppm"
}
try{
    $mode='--embedded'
    if($Network){
        $socket=[Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,0)
        $socket.Start();$port=$socket.LocalEndpoint.Port;$socket.Stop()
        $server=Start-Process -WindowStyle Hidden -PassThru -FilePath "$build/Spatial_Server.exe" -ArgumentList "--port $port --seconds 45" -WorkingDirectory $folder -RedirectStandardOutput "$folder/server.log"
        $end=[datetime]::UtcNow.AddSeconds(20)
        while(!(Select-String "$folder/server.log" -Pattern 'listening' -Quiet)){
            if($server.HasExited -or [datetime]::UtcNow -gt $end){throw 'No listener'}
            Start-Sleep -Milliseconds 50
        }
        $mode="--connect $port"
    }
    if($Traditional){$mode="--traditional $mode"}
    $game=Start-Process -PassThru -FilePath "$build/A_Simple_Little_World.exe" -ArgumentList $mode -WorkingDirectory $folder -RedirectStandardOutput "$folder/play.log" -RedirectStandardError "$folder/error.log"
    $script:offset=0
    Wait-ComparisonEvent 'UI Generation'
    $win=[SpatialMenuProbe]::Find($game.Id,'SpatialClearing')
    [SpatialMenuProbe]::Key($win,53)
    Wait-ComparisonEvent 'Result Workshop OK'
    Save-ComparisonFrame before
    [SpatialMenuProbe]::Click($win,1110,112)
    Wait-ComparisonEvent 'Result Size comparison OK'
    Save-ComparisonFrame overview
    if($Objects -or $Profile){
        foreach($item in 'stool','mug','flower','stove','second-stool'){
            [SpatialMenuProbe]::Key($win,79)
            Wait-ComparisonEvent 'Result Inspect size OK'
            Save-ComparisonFrame $item
            if($Profile -and $item -in 'mug','stove'){
                $old=@(Get-ChildItem -LiteralPath $build -Filter 'profile-*.csv').Count
                [SpatialMenuProbe]::Key($win,114)
                foreach($key in 37,39,39,37,37,39,39,37){[SpatialMenuProbe]::Hold($win,$key,350)}
                [SpatialMenuProbe]::Key($win,115)
                Start-Sleep -Milliseconds 550
                $files=@(Get-ChildItem -LiteralPath $build -Filter 'profile-*.csv' | Sort-Object LastWriteTime)
                if($files.Count -ne $old+1){throw 'Missing frame profile'}
                Copy-Item -LiteralPath $files[-1].FullName -Destination "$folder/$item.csv"
                [SpatialMenuProbe]::Key($win,114)
            }
        }
        [SpatialMenuProbe]::Key($win,32)
        Wait-ComparisonEvent 'Result Inspect size OK'
    }
    [SpatialMenuProbe]::Hold($win,68,380)
    Save-ComparisonFrame walk
    if($Motion){
        [SpatialMenuProbe]::Hold($win,87,1050)
        [SpatialMenuProbe]::Hold($win,83,1050)
        Start-Sleep -Milliseconds 250
    }
    [SpatialMenuProbe]::Click($win,1060,680)
    Wait-ComparisonEvent 'Result Inspect size OK'
    Save-ComparisonFrame small
    foreach($k in 1..8){
        [SpatialMenuProbe]::Key($win,48+$k)
        Wait-ComparisonEvent 'Result Inspect size OK'
        Save-ComparisonFrame "size$k"
    }
    [SpatialMenuProbe]::Key($win,32)
    Wait-ComparisonEvent 'Result Inspect size OK'
    [SpatialMenuProbe]::Click($win,1110,32)
    Wait-ComparisonEvent 'Result Size comparison OK'
    Save-ComparisonFrame after
    if(@(Select-String -Path "$folder/play.log" -Pattern 'Workshop revision=\d+ visible=1').Count -ne 2){throw 'Expected two workshop views'}
    [SpatialMenuProbe]::Key($win,48)
    Wait-ComparisonEvent 'Result Size comparison OK'
    [SpatialMenuProbe]::Key($win,48)
    Wait-ComparisonEvent 'Result Size comparison OK'
    if($Motion){Measure-ComparisonWalk 1;Measure-ComparisonWalk -1}
    Write-Host "Size comparison passed $mode"
} finally {
    if($game -and !$game.HasExited){[void]$game.CloseMainWindow();if(!$game.WaitForExit(5000)){$game.Kill()}}
}
