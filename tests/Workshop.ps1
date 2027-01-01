# A visible window per player on an interactive Windows desktop. All motion,
# commands and captures go through the ordinary Win32 input path. Run serially.
param(
    [string]$Build=(Join-Path $PSScriptRoot '..\build-unified'),
    [ValidateSet('Embedded','Listen','Dedicated')][string]$Mode='Embedded',
    [switch]$Traditional,
    [switch]$Profile
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'DesktopProbe.ps1')
$Build=(Resolve-Path -LiteralPath $Build).Path
$root=New-Item -ItemType Directory -Path (Join-Path $Build ("workshop-$Mode-"+[guid]::NewGuid().ToString("N")))
Write-Host "Workshop evidence in $root"
$game=Join-Path $Build 'A_Simple_Little_World.exe'
$clients=[Collections.Generic.List[Diagnostics.Process]]::new()
$paired=$Mode -ne 'Embedded'
if($paired) {
    $listener=[Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,0)
    $listener.Start()
    $port=$listener.LocalEndpoint.Port
    $listener.Stop()
}
function Wait-WorkshopEvent($v,[string]$event) {
    $end=[datetime]::UtcNow.AddSeconds(40)
    do {
        $lines=@(Get-Content -LiteralPath $v.log)
        while($v.offset -lt $lines.Count) {
            $line=$lines[$v.offset]
            ++$v.offset
            if($line -match "^UI $event$") {
                Write-Host $v.tag $line
                $v.last=$line
                return
            }
            if($line -match '^UI (Session ended|Result .+ (Failed|At limit|Old world or view|Host only|Out of reach|Target changed|Invalid input))') {
                throw "$($v.tag) $line waiting for $event"
            }
        }
        if($v.proc.HasExited){throw "Unexpected $($v.tag) exit waiting for $event"}
        Start-Sleep -Milliseconds 25
    } while([datetime]::UtcNow -lt $end)
    throw "$($v.tag) timeout waiting for $event"
}
function Start-WorkshopViewer([string]$tag,[string]$action,[string]$from) {
    $dir=New-Item -ItemType Directory -Path (Join-Path $root $tag)
    $env:ASLW_CAPTURE_DIR=$env:ASLW_SAVE_DIR=$env:SPATIAL_SAVE_DIR=$dir.FullName
    $env:ASLW_UI_TRACE='1'
    if($from) {
        $slot=if($Traditional){'shared-mesh.srv'}else{'shared-grid.srv'}
        $terrain=New-Item -ItemType Directory -Path "$dir/Terrain"
        Copy-Item -LiteralPath "$from/Terrain/$slot" -Destination "$terrain/$slot"
    }
    $arguments=@()
    if($Traditional){$arguments+='--traditional'}
    $arguments+=$action
    if($paired){$arguments+=$port}
    $log=Join-Path $dir 'play.log'
    $proc=Start-Process -FilePath $game -ArgumentList $arguments -WorkingDirectory $dir -PassThru -RedirectStandardOutput $log -RedirectStandardError (Join-Path $dir 'errors.log')
    $null=$proc.Handle
    $clients.Add($proc)
    $v=@{tag=$tag;proc=$proc;log=$log;offset=0;dir=$dir}
    Wait-WorkshopEvent $v $action
    Wait-WorkshopEvent $v 'Generation [0-9]+'
    return $v
}
function Get-WorkshopWindow($v,[string]$type='SpatialClearing') {
    $end=[datetime]::UtcNow.AddSeconds(10)
    do {
        $window=[SpatialMenuProbe]::Find($v.proc.Id,$type)
        if($window -ne [IntPtr]::Zero){return $window}
        Start-Sleep -Milliseconds 25
    } while([datetime]::UtcNow -lt $end)
    throw "No $type window for $($v.tag)"
}
function Send-WorkshopKey($v,[int]$key,[string]$event) {
    [SpatialMenuProbe]::Key((Get-WorkshopWindow $v),$key)
    if($event){Wait-WorkshopEvent $v $event}
}
function Invoke-WorkshopCommands($v,[string]$keys,[string]$result='OK') {
    $actions=@{'1'='Plot';'2'='Oak';'3'='River';'4'='View';'5'='Workshop';'6'='Range';'7'='West pier';'8'='East pier';'9'='Cistern'
        X='Dig';R='Restore';C='Axe';G='Gather';V='Timber';Y='Parcel';J='Sawbench';I='Ignite';O='Door';K='Damper';M='Sash'
        U='Dose';P='Pause';Z='Valve';T='Cup';F='Decant'}
    foreach($key in $keys.ToCharArray()) {
        $label=$actions[[string]$key]
        if(!$label){throw "Unknown key $key"}
        Send-WorkshopKey $v ([int]$key) "Result $label ($result)"
    }
}
function Save-WorkshopView($v,[string]$name,[switch]$Clean) {
    if($Clean){Send-WorkshopKey $v 72}
    Start-Sleep -Milliseconds 180
    Send-WorkshopKey $v 123 'Workshop revision=.+'
    $state=@{}
    foreach($part in ($v.last -split ' ' | Select-Object -Skip 2)) {
        $field,$value=$part -split '='
        $state[$field]=[long]$value
    }
    Wait-WorkshopEvent $v 'Captured'
    $file=@(Get-ChildItem -LiteralPath $v.dir -Filter 'capture-*.ppm')
    if($file.Count -ne 1 -or $file[0].Length -lt 6000000){throw "Missing image $name"}
    Rename-Item -LiteralPath $file[0].FullName -NewName "$name.ppm"
    if($Clean){Send-WorkshopKey $v 72}
    $v.state=$state
}
function Exit-WorkshopViewer($v) {
    $menu=if($paired){'Multiplayer'}else{'Paused'}
    Send-WorkshopKey $v 27 $menu
    $window=Get-WorkshopWindow $v SpatialFrontEnd
    foreach($key in 35,13){[SpatialMenuProbe]::Key($window,$key)}
    if(!$v.proc.WaitForExit(15000)){throw 'Stalled game shutdown'}
    $v.proc.WaitForExit()
    if($v.proc.ExitCode -ne 0){throw "Unexpected $($v.tag) return code"}
}
$vars=@{}
foreach($key in 'ASLW_SAVE_DIR','SPATIAL_SAVE_DIR','ASLW_CAPTURE_DIR','ASLW_UI_TRACE'){
    $vars[$key]=[Environment]::GetEnvironmentVariable($key)
}
try {
    if($Mode -eq 'Dedicated') {
        $service=Start-Process -FilePath (Join-Path $Build 'Spatial_Server.exe') -WorkingDirectory $root -ArgumentList "--allow-admin --seconds 75 --save workshop.srv --port $port" -WindowStyle Hidden -PassThru -RedirectStandardOutput "$root/server.log" -RedirectStandardError "$root/errors.log"
        $null=$service.Handle
        $end=[datetime]::UtcNow.AddSeconds(20)
        while(!(Select-String -Path "$root/server.log" -SimpleMatch 'listening' -Quiet)) {
            if($service.HasExited -or [datetime]::UtcNow -gt $end){throw 'No dedicated service'}
            Start-Sleep -Milliseconds 50
        }
        $a=Start-WorkshopViewer owner --connect
    } elseif($paired){$a=Start-WorkshopViewer owner --host}
    else {$a=Start-WorkshopViewer owner --embedded}
    if($paired) {
        $b=Start-WorkshopViewer guest --connect
        Invoke-WorkshopCommands $b P 'Host only'
        Send-WorkshopKey $b 116 'Result Save Host only'
    }
    # Travel via the real browser, then exercise the keyboard bookmarks.
    Send-WorkshopKey $a 121 'World Laboratory'
    $menu=Get-WorkshopWindow $a SpatialFrontEnd
    foreach($k in 36,13){[SpatialMenuProbe]::Key($menu,$k)}
    Wait-WorkshopEvent $a 'Riverlands'
    foreach($k in 36,40,40,40,40,13){[SpatialMenuProbe]::Key($menu,$k)}
    Wait-WorkshopEvent $a 'Result Workshop OK'
    Save-WorkshopView $a yard
    Invoke-WorkshopCommands $a J 'At limit'
    Invoke-WorkshopCommands $a 6
    Invoke-WorkshopCommands $a I 'At limit'
    Save-WorkshopView $a cold -Clean
    Invoke-WorkshopCommands $a 1X
    if($paired) {
        # Both players reach for the same parcel. Either one may win.
        Start-Sleep -Milliseconds 200
        foreach($v in $a,$b){Send-WorkshopKey $v 89}
        foreach($v in $a,$b){Wait-WorkshopEvent $v 'Result Parcel (OK|Target changed|At limit)'}
        if(($a.last -match ' OK$') -eq ($b.last -match ' OK$')){throw 'Parcel reservation was not exclusive'}
        if($b.last -match ' OK$'){Invoke-WorkshopCommands $b Y;Invoke-WorkshopCommands $a Y}
    } else {Invoke-WorkshopCommands $a Y}
    Save-WorkshopView $a carried
    if(!$a.state.rock -or $a.state.parcels -ne 1){throw 'Missing parcel'}
    Invoke-WorkshopCommands $a R 'Target changed'
    Invoke-WorkshopCommands $a 7Y
    Save-WorkshopView $a west
    Invoke-WorkshopCommands $a 1XY8Y5
    Save-WorkshopView $a piers -Clean
    if(!$a.state.west -or !$a.state.east -or $a.state.parcels -ne 2){throw 'Missing support'}
    Invoke-WorkshopCommands $a 2
    Save-WorkshopView $a oak
    Invoke-WorkshopCommands $a CCCC
    Save-WorkshopView $a fall
    $end=[datetime]::UtcNow.AddSeconds(22)
    while(!(Select-String -Path $a.log -SimpleMatch 'UI Settled log' -Quiet)) {
        if([datetime]::UtcNow -gt $end){throw 'Oak did not settle'}
        Start-Sleep -Milliseconds 60
    }
    Invoke-WorkshopCommands $a 2G
    Save-WorkshopView $a gathered
    if(!$a.state.wood -or !$a.state.timberL){throw 'No wood in the cart'}
    Invoke-WorkshopCommands $a 5V
    Save-WorkshopView $a beam -Clean
    if(!$a.state.bridge -or $a.state.wood){throw 'Unsupported beam'}
    Invoke-WorkshopCommands $a 7
    Invoke-WorkshopCommands $a Y 'At limit'
    if($paired) {
        Invoke-WorkshopCommands $b 5
        Save-WorkshopView $b bridge
        if(!$b.state.bridge){throw 'Guest missed beam placement'}
        if($Mode -eq 'Listen') {
            # Another player can take the actual beam. The first player
            # cannot spend that reservation at the bench.
            Invoke-WorkshopCommands $b V
            Save-WorkshopView $b checkedout
            if(!$b.state.wood -or $b.state.bridge){throw 'Guest missed beam checkout'}
            Invoke-WorkshopCommands $a 5
            Invoke-WorkshopCommands $a J 'At limit'
            Invoke-WorkshopCommands $b V7
            Save-WorkshopView $a replaced
            if(!$a.state.bridge -or $a.state.deposit){throw 'Competing use changed the beam'}
        }
    }
    Invoke-WorkshopCommands $a 5VJJJ
    Save-WorkshopView $a split
    if($a.state.bridge -or !$a.state.deposit -or $a.state.bench -ne 15){throw 'Missing split wood'}
    Invoke-WorkshopCommands $a JJ6
    Save-WorkshopView $a fuel
    if($a.state.fire -ne 1 -or $a.state.fuelJ -ne 6300000){throw 'Firebox did not receive a quarter'}
    Invoke-WorkshopCommands $a I
    Save-WorkshopView $a fire -Clean
    $lit=$a.state
    if(!$lit.burning -or $lit.watts -le 0 -or $lit.fuelJ -ge 6300000){throw 'No active fire'}
    Invoke-WorkshopCommands $a K
    Save-WorkshopView $a restricted
    if($a.state.flue -eq $lit.flue -or $a.state.outMl -eq $lit.outMl){throw 'No flue response'}
    Invoke-WorkshopCommands $a KMO5
    Save-WorkshopView $a open -Clean
    if(!$a.state.door -or !$a.state.sash){throw 'No aperture response'}
    Invoke-WorkshopCommands $a 9TZ
    Start-Sleep -Milliseconds 900
    Save-WorkshopView $a running
    if(!$a.state.valve -or !$a.state.tap -or !$a.state.cupG){throw 'Cup remained empty'}
    Invoke-WorkshopCommands $a ZT6FU
    Save-WorkshopView $a heated
    if(!$a.state.transferG -or !$a.state.panG){throw 'No transfer to pan'}
    $before=$a.state
    if($paired){
        Invoke-WorkshopCommands $b 6
        Save-WorkshopView $b shared
        if(!$b.state.burning -or !$b.state.transferG){throw 'Guest missed active installation'}
        if($Mode -eq 'Listen') {
            Invoke-WorkshopCommands $b K
            Save-WorkshopView $a guestClosed
            if($a.state.flue -or $a.state.watts){throw 'Host missed guest closure'}
            Invoke-WorkshopCommands $b K
            Save-WorkshopView $a guestOpened
            if(!$a.state.flue -or !$a.state.watts){throw 'Host missed guest reopening'}
            $before=$a.state
        }
        if($Profile) {
            # Both clients keep presenting. One stays by the hot range and
            # the other fills the river and watches it flow.
            Invoke-WorkshopCommands $b 3
            Send-WorkshopKey $a 114
            Send-WorkshopKey $b 114
            Send-WorkshopKey $b 70 'Result Fill OK'
            Start-Sleep -Seconds 6
            foreach($v in @($a,$b)){
                $old=@(Get-ChildItem -LiteralPath $Build -Filter 'profile-*.csv').Count
                Send-WorkshopKey $v 115
                Start-Sleep -Milliseconds 500
                $files=@(Get-ChildItem -LiteralPath $Build -Filter 'profile-*.csv' | Sort-Object LastWriteTime)
                if($files.Count -ne $old+1){throw 'Missing frame profile'}
                Copy-Item -LiteralPath $files[-1].FullName -Destination "$($v.dir)/frames.csv"
                Send-WorkshopKey $v 114
            }
        }
        Exit-WorkshopViewer $b
    }
    Invoke-WorkshopCommands $a 3
    Save-WorkshopView $a away
    if($a.state.visible){throw 'Workshop detail followed observer'}
    Start-Sleep -Milliseconds 1100
    Invoke-WorkshopCommands $a 6P
    Save-WorkshopView $a returned
    $saved=$a.state
    if($saved.ticks -le $before.ticks -or $saved.fuelJ -ge $before.fuelJ){throw 'No unobserved burn'}
    Send-WorkshopKey $a 116 'Result Save OK'
    Invoke-WorkshopCommands $a IO
    Save-WorkshopView $a changed
    if($a.state.burning -or $a.state.door){throw 'Perturbation failed'}
    if($paired){
        $c=Start-WorkshopViewer reconnect --connect
        Invoke-WorkshopCommands $c 6
        Save-WorkshopView $c before
        if($c.state.burning -or $c.state.door){throw 'Stale reconnect'}
    }
    Send-WorkshopKey $a 120 'Generation 2'
    $viewers=@($a)
    if($paired){Wait-WorkshopEvent $c 'Generation 2';$viewers+=$c}
    foreach($v in $viewers) {
        Invoke-WorkshopCommands $v 6
        Save-WorkshopView $v restored
        foreach($field in $saved.Keys) {
            if($v.state[$field] -ne $saved[$field]){throw "$($v.tag) restored $field differs"}
        }
        $v.proc.Refresh()
        Write-Host "$($v.tag) peak working set $($v.proc.PeakWorkingSet64) bytes"
    }
    Invoke-WorkshopCommands $a P
    if($paired){Exit-WorkshopViewer $c}
    Exit-WorkshopViewer $a
    if(!$paired) {
        # Initial startup must accept terrain with pre-existing edits.
        $d=Start-WorkshopViewer restart --resume $a.dir
        Invoke-WorkshopCommands $d 6
        Save-WorkshopView $d resume
        foreach($field in $saved.Keys) {
            if($d.state[$field] -ne $saved[$field]){throw "Fresh process restored $field differs"}
        }
        Exit-WorkshopViewer $d
    }
    if($service) {
        if(!$service.WaitForExit(80000) -or $service.ExitCode -ne 0){throw 'Server did not stop cleanly'}
    }
    Write-Host "$Mode workshop graphical checks passed"
} finally {
    foreach($key in $vars.Keys){[Environment]::SetEnvironmentVariable($key,$vars[$key])}
    foreach($proc in $clients) {
        if(!$proc.HasExited) {
            [void]$proc.CloseMainWindow()
            if(!$proc.WaitForExit(5000)){$proc.Kill()}
        }
    }
    if($service -and !$service.HasExited){[void]$service.WaitForExit(80000)}
}
