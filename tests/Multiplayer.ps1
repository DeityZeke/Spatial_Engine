# Run serially on an interactive Windows desktop. Each client gets a fresh
# directory and every command goes through the normal game window.
param([string]$Build=(Join-Path $PSScriptRoot '..\build-unified'),[switch]$Listen,[string]$ResumeFrom)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'DesktopProbe.ps1')
$Build=(Resolve-Path -LiteralPath $Build).Path
$root=New-Item -ItemType Directory -Path (Join-Path $Build ("pair-"+[guid]::NewGuid().ToString("N")))
"Pair artifacts in $root"
$game=Join-Path $Build 'A_Simple_Little_World.exe'
$socket=[Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,0)
$socket.Start()
$port=$socket.LocalEndpoint.Port
$socket.Stop()
$world=Join-Path $root 'pair.srv'
$children=[Collections.Generic.List[Diagnostics.Process]]::new()
function Wait-PlayEvent($viewer,[string]$event) {
    $deadline=[DateTime]::UtcNow.AddSeconds(45)
    do {
        $lines=@(Get-Content -LiteralPath $viewer.log)
        while($viewer.offset -lt $lines.Count) {
            $line=$lines[$viewer.offset]
            ++$viewer.offset
            if($line -match "^UI $event$") {Write-Host $viewer.tag $line;return}
            if($line -match '^UI (Session ended|Result .+ (Failed|At limit|Out of reach|Target changed|Invalid input))'){
                throw "$($viewer.tag) $line waiting for $event"
            }
        }
        if($viewer.process.HasExited){throw "Unexpected $($viewer.tag) exit"}
        Start-Sleep -Milliseconds 35
    } while([DateTime]::UtcNow -lt $deadline)
    throw "$($viewer.tag) timeout waiting for $event"
}
function Start-Viewer([string]$tag,[string]$mode) {
    $dir=New-Item -ItemType Directory -Path (Join-Path $root $tag)
    $env:ASLW_SAVE_DIR=$env:SPATIAL_SAVE_DIR=$env:ASLW_CAPTURE_DIR=$dir.FullName
    $env:ASLW_UI_TRACE='1'
    $log=Join-Path $dir 'play.log'
    $arguments=@($mode)
    if($mode -eq '--resume'){
        $terrain=New-Item -ItemType Directory -Path "$dir/Terrain"
        Copy-Item -LiteralPath $ResumeFrom -Destination "$terrain/shared-grid.srv"
    } else {$arguments+=$port}
    $proc=Start-Process -FilePath $game -ArgumentList $arguments -WorkingDirectory $dir -PassThru -RedirectStandardOutput $log -RedirectStandardError (Join-Path $dir 'errors.log')
    $null=$proc.Handle
    $children.Add($proc)
    $viewer=@{tag=$tag;process=$proc;log=$log;offset=0;dir=$dir}
    Wait-PlayEvent $viewer $mode
    Wait-PlayEvent $viewer 'Generation [0-9]+'
    return $viewer
}
function Get-PlayWindow($v,[string]$type='SpatialClearing') {
    $until=[DateTime]::UtcNow.AddSeconds(8)
    do {
        $w=[SpatialMenuProbe]::Find($v.process.Id,$type)
        if($w -ne [IntPtr]::Zero){return $w}
        Start-Sleep -Milliseconds 25
    } while([DateTime]::UtcNow -lt $until)
    throw "No $type window for $($v.tag)"
}
function Invoke-PlayKey($v,[int]$key,[string]$event) {
    [SpatialMenuProbe]::Key((Get-PlayWindow $v),$key)
    if($event){Wait-PlayEvent $v $event}
}
function Save-PlayView($v,[string]$name) {
    Start-Sleep -Milliseconds 380
    Invoke-PlayKey $v 123 'Captured'
    $file=@(Get-ChildItem -LiteralPath $v.dir -Filter 'capture-*.ppm')
    if($file.Count -ne 1 -or $file[0].Length -lt 1000000){throw 'Missing image'}
    Rename-Item -LiteralPath $file[0].FullName -NewName "$name.ppm"
}
function Visit-Wheel($v) {
    Invoke-PlayKey $v 121 'World Laboratory'
    $window=Get-PlayWindow $v SpatialFrontEnd
    foreach($key in 36,40,13){[SpatialMenuProbe]::Key($window,$key)}
    Wait-PlayEvent $v 'Hydraulic machinery'
    foreach($key in 36,13){[SpatialMenuProbe]::Key($window,$key)}
    Wait-PlayEvent $v 'Station Delayed waterwheel'
}
function Exit-Viewer($v,[string]$menu='Multiplayer') {
    Invoke-PlayKey $v 27 $menu
    $window=Get-PlayWindow $v SpatialFrontEnd
    foreach($key in 35,13){[SpatialMenuProbe]::Key($window,$key)}
    if(!$v.process.WaitForExit(15000)){throw "Client shutdown stalled"}
    $v.process.WaitForExit()
    if($v.process.ExitCode -ne 0){throw "Client failed on exit"}
}
$vars=@{}
foreach($key in 'ASLW_SAVE_DIR','SPATIAL_SAVE_DIR','ASLW_CAPTURE_DIR','ASLW_UI_TRACE'){
    $vars[$key]=[Environment]::GetEnvironmentVariable($key)
}
try {
    if($ResumeFrom) {
        $viewer=Start-Viewer private --resume
        Visit-Wheel $viewer
        Save-PlayView $viewer resumed
        Invoke-PlayKey $viewer 116 'Result Save OK'
        Exit-Viewer $viewer 'Paused'
        & (Join-Path $Build 'Spatial_Server.exe') --save "$($viewer.dir)/Terrain/shared-grid.srv" --resume --ticks 120
        if($LASTEXITCODE){throw 'Dedicated reload of private copy failed'}
        'Shared to private to offline server passed'
        return
    }
    if($Listen){$a=Start-Viewer owner --host}
    else {
        $service=Start-Process -FilePath (Join-Path $Build 'Spatial_Server.exe') -WorkingDirectory $root -ArgumentList "--allow-admin --seconds 120 --save pair.srv --port $port" -WindowStyle Hidden -PassThru -RedirectStandardOutput "$root/server.log" -RedirectStandardError "$root/errors.log"
        $children.Add($service)
        $deadline=[DateTime]::UtcNow.AddSeconds(25)
        while(!(Select-String -Path "$root/server.log" -Pattern 'listening' -Quiet)) {
            if($service.HasExited -or [DateTime]::UtcNow -ge $deadline){throw 'Dedicated server did not start'}
            Start-Sleep -Milliseconds 80
        }
        $a=Start-Viewer owner --connect
    }
    $b=Start-Viewer guest --connect
    Save-PlayView $a together
    Invoke-PlayKey $b 80 'Result Pause Host only'
    Invoke-PlayKey $a 88 'Result Dig OK'
    Save-PlayView $b dug
    Invoke-PlayKey $b 82 'Result Restore OK'
    [SpatialMenuProbe]::Hold((Get-PlayWindow $b),68,360)
    Invoke-PlayKey $b 52 'Result View OK'
    Invoke-PlayKey $a 50 'Result Oak OK'
    Invoke-PlayKey $a 76 'Result Leaves OK'
    foreach($cut in 1..4){Invoke-PlayKey $a 67 'Result Axe OK'}
    Save-PlayView $b fall
    foreach($v in $a,$b){Invoke-PlayKey $v 51 'Result River OK'}
    Invoke-PlayKey $a 70 'Result Fill OK'
    Save-PlayView $b river
    Invoke-PlayKey $a 116 'Result Save OK'
    if(!$Listen -and !(Test-Path -LiteralPath $world)){throw 'No server save'}
    Invoke-PlayKey $b 84 'Result Recover OK'
    Invoke-PlayKey $a 120 'Generation 2'
    Wait-PlayEvent $b 'Generation 2'
    foreach($v in $a,$b){Visit-Wheel $v}
    Invoke-PlayKey $a 86 'Result Experiment OK'
    Invoke-PlayKey $a 32 'Result Experiment OK'
    Save-PlayView $b wheel
    Invoke-PlayKey $a 116 'Result Save OK'
    foreach($proc in $children) {
        $proc.Refresh()
        "Concurrent $($proc.ProcessName) peak_working_bytes $($proc.PeakWorkingSet64) private_bytes $($proc.PrivateMemorySize64)"
    }
    Exit-Viewer $b
    $c=Start-Viewer reconnect --connect
    Visit-Wheel $c
    Save-PlayView $c return
    Invoke-PlayKey $a 8 'Result Experiment OK'
    Invoke-PlayKey $a 120 'Generation 3'
    Wait-PlayEvent $c 'Generation 3'
    Visit-Wheel $c
    Save-PlayView $c restored
    Exit-Viewer $c
    Exit-Viewer $a
    if(!$Listen) {
        Start-Sleep -Seconds 3
        if($service.HasExited){throw 'Dedicated server stopped with the clients'}
        $empty=@(Select-String -Path "$root/server.log" -Pattern 'physical (\d+) peers 0'|ForEach-Object {[long]$_.Matches[0].Groups[1].Value})
        if($empty.Count -lt 2 -or $empty[-1] -le $empty[-2]){throw 'No unobserved advancement'}
        "Dedicated simulation advanced through $($empty[-1]) physical steps"
    }
    'Graphical pair passed'
} finally {
    foreach($key in $vars.Keys){[Environment]::SetEnvironmentVariable($key,$vars[$key])}
    foreach($proc in $children) {
        if(!$proc.HasExited) {
            if($proc -eq $service){[void]$proc.WaitForExit(125000)}
            else {[void]$proc.CloseMainWindow();[void]$proc.WaitForExit(5000)}
            if(!$proc.HasExited){$proc.Kill()}
        }
    }
}
