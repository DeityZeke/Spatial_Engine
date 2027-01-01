param([string]$Build='build-size',[switch]$Network,[switch]$Traditional)
$ErrorActionPreference="Stop"
. "$PSScriptRoot/DesktopProbe.ps1"
$build=(Resolve-Path -LiteralPath $Build).Path
$folder=New-Item -ItemType Directory -Path (Join-Path $Build ("sizes-"+[guid]::NewGuid().ToString("N")))
Write-Host "Captures in $folder"
$env:ASLW_CAPTURE_DIR=$env:ASLW_SAVE_DIR=$env:SPATIAL_SAVE_DIR=$folder.FullName
$env:ASLW_UI_TRACE='1'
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
    [SpatialMenuProbe]::Hold($win,68,380)
    Save-ComparisonFrame walk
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
    Write-Host "Size comparison passed $mode"
} finally {
    if($game -and !$game.HasExited){[void]$game.CloseMainWindow();if(!$game.WaitForExit(5000)){$game.Kill()}}
}
