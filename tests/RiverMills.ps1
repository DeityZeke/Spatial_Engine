# A visible window per player on an interactive Windows desktop. All motion,
# commands and captures go through the ordinary Win32 input path. Run serially.
param(
    [string]$Build=(Join-Path $PSScriptRoot '..\build-unified'),
    [ValidateSet('Embedded','Listen','Dedicated','Studio')][string]$Mode='Embedded',
    [switch]$Traditional,
    [switch]$Objects,
    [switch]$Entry,
    [switch]$Room,
    [switch]$Garden,
    [switch]$Orchard,
    [switch]$Branch,
    [switch]$Crown,
    [switch]$Camera,
    [switch]$Stones,
    [switch]$House,
    [switch]$Recall,
    [switch]$Profile
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'DesktopProbe.ps1')
if($Camera){$Crown=$true}
if($Recall -and !$Orchard -and !$Branch){throw 'Use -Recall with -Orchard or -Branch'}
if($Garden -or $Orchard -or $Branch -or $Crown -or $Stones -or $House){$Room=$true}
if($Room -and (!$Objects -or $Mode -ne 'Studio' -or $Entry)){throw 'Use -Room with Studio objects only'}
if($Entry -and (!$Objects -or $Mode -ne 'Studio' -or $Profile)){throw 'Use -Entry with -Mode Studio -Objects'}
if($Profile -and $Mode -ne 'Embedded' -and !($Objects -and $Mode -eq 'Studio')){throw 'Use -Profile with Embedded or Studio objects'}
$Build=(Resolve-Path -LiteralPath $Build).Path
$root=New-Item -ItemType Directory -Path (Join-Path $Build ("mill-$Mode-"+[guid]::NewGuid().ToString("N")))
Write-Host "Mill evidence in $root"
$game=Join-Path $Build 'A_Simple_Little_World.exe'
$clients=[Collections.Generic.List[Diagnostics.Process]]::new()
$paired=$Mode -in 'Listen','Dedicated'
if($paired) {
    $listener=[Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,0)
    $listener.Start()
    $port=$listener.LocalEndpoint.Port
    $listener.Stop()
}
function Wait-MillEvent($v,[string]$event) {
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
function Start-MillViewer([string]$tag,[string]$action) {
    $dir=New-Item -ItemType Directory -Path (Join-Path $root $tag)
    $env:ASLW_CAPTURE_DIR=$env:ASLW_SAVE_DIR=$env:SPATIAL_SAVE_DIR=$dir.FullName
    $env:ASLW_UI_TRACE='1'

    $arguments=@()
    if($Traditional){$arguments+='--traditional'}
    $arguments+=$action
    if($paired){$arguments+=$port}
    $log=Join-Path $dir 'play.log'
    $proc=Start-Process -FilePath $game -ArgumentList $arguments -WorkingDirectory $dir -PassThru -RedirectStandardOutput $log -RedirectStandardError (Join-Path $dir 'errors.log')
    $null=$proc.Handle
    $clients.Add($proc)
    $v=@{tag=$tag;proc=$proc;log=$log;offset=0;dir=$dir}
    Wait-MillEvent $v $action
    Wait-MillEvent $v 'Generation [0-9]+'
    return $v
}
function Get-MillWindow($v,[string]$type='SpatialClearing') {
    $end=[datetime]::UtcNow.AddSeconds(10)
    do {
        $window=[SpatialMenuProbe]::Find($v.proc.Id,$type)
        if($window -ne [IntPtr]::Zero){return $window}
        Start-Sleep -Milliseconds 25
    } while([datetime]::UtcNow -lt $end)
    throw "No $type window for $($v.tag)"
}
function Send-MillKey($v,[int]$key,[string]$event) {
    [SpatialMenuProbe]::Key((Get-MillWindow $v),$key)
    if($event){Wait-MillEvent $v $event}
}
function Save-MillView($v,[string]$name,[switch]$Clean) {
    if($Clean){Send-MillKey $v 72}
    Start-Sleep -Milliseconds 180
    $pattern=if($Objects){'Objects rev=.+'}else{'Mill id=.+'}
    Send-MillKey $v 123 $pattern
    $state=@{}
    foreach($part in ($v.last -split ' ' | Select-Object -Skip 2)) {
        $field,$value=$part -split '='
        $state[$field]=[long]$value
    }
    Wait-MillEvent $v 'Captured'
    $file=@(Get-ChildItem -LiteralPath $v.dir -Filter 'capture-*.ppm')
    if($file.Count -ne 1 -or $file[0].Length -lt 6000000){throw "Missing image $name"}
    Rename-Item -LiteralPath $file[0].FullName -NewName "$name.ppm"
    if($Clean){Send-MillKey $v 72}
    $v.state=$state
}
function Exit-MillViewer($v) {
    $menu=if($paired){'Multiplayer'}else{'Paused'}
    Send-MillKey $v 27 $menu
    $window=Get-MillWindow $v SpatialFrontEnd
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

    if($Mode -eq 'Studio' -and !$Objects) {
        $a=Start-MillViewer studio --studio
        Wait-MillEvent $a 'Generation 2'
        Save-MillView $a original
        $base=$a.state
        if(!$base.studio -or !$base.editing -or !$base.visible){throw 'No editor'}
        if($base.count -ne 3){throw 'Expected the three authored sites'}
        Send-MillKey $a 45 'Generation [0-9]+'
        Save-MillView $a duplicate
        if($a.state.id -eq $base.id -or $a.state.count -ne 4){throw 'Duplicate shares identity'}
        $copy=$a.state
        [SpatialMenuProbe]::Click((Get-MillWindow $a),290,140)
        Wait-MillEvent $a 'Generation [0-9]+'
        Save-MillView $a adjusted
        if($a.state.radius -ne $base.radius+10){throw 'Graphical radius adjustment failed'}
        Send-MillKey $a 38
        Send-MillKey $a 38
        Send-MillKey $a 38
        Send-MillKey $a 39 'Generation [0-9]+'
        Save-MillView $a rotated
        if($a.state.yaw -ne 90){throw 'Wrong orientation'}
        Send-MillKey $a 40
        Send-MillKey $a 39 'Generation [0-9]+'
        Save-MillView $a moved
        $moved=$a.state
        if($moved.x -ne $copy.x+1){throw 'Wrong position'}
        Send-MillKey $a 118
        Save-MillView $a saved
        if(!(Test-Path "$($a.dir)/Studio/river-mills.aslw")){throw 'No draft'}
        Send-MillKey $a 46 'Generation [0-9]+'
        Send-MillKey $a 119 'Generation [0-9]+'
        foreach($i in 1..3){Send-MillKey $a 9 'Generation [0-9]+'}
        Save-MillView $a reloaded
        foreach($field in 'count','id','x','z','yaw','radius') {
            if($a.state[$field] -ne $moved[$field]){throw "Draft lost $field"}
        }
        Send-MillKey $a 117
        Send-MillKey $a 88 'Result Gate OK'
        Start-Sleep -Milliseconds 1200
        Save-MillView $a test
        if($a.state.editing -or $a.state.work -le 0){throw 'Edited world did not drive its load'}
        Send-MillKey $a 117
        Send-MillKey $a 46 'Generation [0-9]+'
        foreach($i in 1..2){
            Send-MillKey $a 9 'Generation [0-9]+'
            Send-MillKey $a 46 'Generation [0-9]+'
        }
        Send-MillKey $a 46
        Save-MillView $a refused
        if($a.state.count -ne 1 -or $a.state.id -ne $base.id){throw 'Unsafe deletion'}
        Exit-MillViewer $a
        Write-Host 'Studio editing and playback passed'
        return
    }
    if($Mode -eq 'Studio'){
        if($Entry){
            # Isolate this extra binding and comparison plan from the installed game.
            $package=New-Item -Type Directory -Path "$root/package"
            Copy-Item -LiteralPath "$Build/objects" -Destination $package.FullName -Recurse
            Get-ChildItem -LiteralPath $Build -File | Where-Object {
                $_.Name -eq 'A_Simple_Little_World.exe' -or $_.Extension -in '.spv','.asl','.mills'
            } | Copy-Item -Destination $package.FullName
            $game="$package/A_Simple_Little_World.exe"
            $path="$package/objects/materials.txt"
            $catalogue=[IO.File]::ReadAllText($path).Replace([string][char]13,'')
            if(!$catalogue.StartsWith("MATERIALS1 71`n")){throw 'Unexpected catalogue'}
            $catalogue=$catalogue.Replace('MATERIALS1 71','MATERIALS1 72').Replace('FOCUS1 5',"landing.mvx 3 17 timber 18 timber 11 brass`nFOCUS1 6`nlanding.mvx 0.5 0.23 0.50")
            [IO.File]::WriteAllText($path,$catalogue)
            [IO.File]::WriteAllText("$package/objects/finishes.plan","WORKSHOP1 1`n761 landing.mvx 3.65 -2.7 0`n")
        }
        $a=Start-MillViewer studio --studio
        Wait-MillEvent $a 'Generation 2'
        if($House){. (Join-Path $PSScriptRoot 'HouseStudio.ps1')}
        elseif($Stones){. (Join-Path $PSScriptRoot 'StoneStudio.ps1')}
        elseif($Crown){. (Join-Path $PSScriptRoot 'CrownStudio.ps1')}
        elseif($Branch){. (Join-Path $PSScriptRoot 'BranchStudio.ps1')}
        elseif($Orchard){. (Join-Path $PSScriptRoot 'OrchardStudio.ps1')}
        elseif($Garden){. (Join-Path $PSScriptRoot 'GardenStudio.ps1')}
        elseif($Room){. (Join-Path $PSScriptRoot 'RoomStudy.ps1')}
        elseif($Entry){. (Join-Path $PSScriptRoot 'EntryStudy.ps1')}
        else{. (Join-Path $PSScriptRoot 'ObjectStudio.ps1')}
        Exit-MillViewer $a
        Write-Host 'Object Studio graphical checks passed'
        return
    }
    if($Mode -eq 'Dedicated') {
        $service=Start-Process -FilePath (Join-Path $Build 'Spatial_Server.exe') -WorkingDirectory $root -ArgumentList "--allow-admin --seconds 45 --save mills.srv --port $port" -WindowStyle Hidden -PassThru -RedirectStandardOutput "$root/server.log" -RedirectStandardError "$root/errors.log"
        $null=$service.Handle
        $end=[datetime]::UtcNow.AddSeconds(20)
        while(!(Select-String -Path "$root/server.log" -SimpleMatch 'listening' -Quiet)) {
            if($service.HasExited -or [datetime]::UtcNow -gt $end){throw 'No dedicated service'}
            Start-Sleep -Milliseconds 50
        }
        $a=Start-MillViewer owner --connect
    } elseif($paired){$a=Start-MillViewer owner --host}
    else {$a=Start-MillViewer owner --embedded}
    if($paired) {
        $b=Start-MillViewer guest --connect
        if(!$Objects){Send-MillKey $b 112 'Result Mill OK'}
        Send-MillKey $b 122 'Result Advance mill Host only'
        Send-MillKey $b 116 'Result Save Host only'
    }
    if($Objects){
        . (Join-Path $PSScriptRoot 'WorkshopObjects.ps1')
        if($paired){Exit-MillViewer $b}
        Exit-MillViewer $a
        if($service -and (!$service.WaitForExit(80000) -or $service.ExitCode -ne 0)){throw 'Server did not stop cleanly'}
        Write-Host "$Mode workshop object graphical checks passed"
        return
    }
    # The F10 browser points to the ordinary authority and its real site.
    Send-MillKey $a 121 'World Laboratory'
    $menu=Get-MillWindow $a SpatialFrontEnd
    foreach($k in 36,13){[SpatialMenuProbe]::Key($menu,$k)}
    Wait-MillEvent $a 'Riverlands'
    foreach($k in 35,38,38,13){[SpatialMenuProbe]::Key($menu,$k)}
    Wait-MillEvent $a 'Result Mill OK'
    Save-MillView $a first
    if(!$a.state.visible -or $a.state.studio -or $a.state.count -ne 3){throw 'Expected three Riverlands sites'}
    $original=$a.state
    if($Profile) {
        # Profile full rendering of a working and a stopped mill. A gentle
        # camera turn forces actual redraws under both conditions.
        foreach($condition in 'stopped','working') {
            Send-MillKey $a 112 'Result Mill OK'
            Send-MillKey $a 114
            if($condition -eq 'working'){Send-MillKey $a 88 'Result Gate OK'}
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
        Save-MillView $a running
        Exit-MillViewer $a
        Write-Host 'Visible mill frame captures complete'
        return
    }
    Send-MillKey $a 80 'Result Pause OK'
    Send-MillKey $a 113 'Result Next mill OK'
    Save-MillView $a second -Clean
    if($a.state.id -eq $original.id -or $a.state.radius -eq $original.radius){throw 'No second geometry'}
    Send-MillKey $a 113 'Result Next mill OK'
    Save-MillView $a third -Clean
    if($a.state.id -ne 403 -or $a.state.radius -ne 660){throw 'No third geometry'}
    Send-MillKey $a 112 'Result Mill OK'
    Send-MillKey $a 86 'Result Clutch OK'
    Send-MillKey $a 76 'Result Mill load At limit'
    Send-MillKey $a 86 'Result Clutch OK'
    Send-MillKey $a 76 'Result Mill load OK'
    if($paired) {
        # The owner's acknowledgement can precede replication to the guest.
        # Check the actual revision before asking the guest to operate it.
        Save-MillView $a loaded
        foreach($attempt in 1..6) {
            Save-MillView $b "loaded-$attempt"
            if($b.state.id -ne $a.state.id){throw 'Guest targeting different mill'}
            if($b.state.revision -eq $a.state.revision){break}
        }
        if($b.state.revision -ne $a.state.revision){throw 'Load change not replicated'}
        Send-MillKey $b 88 'Result Gate OK'
        Save-MillView $a opened
        if(!$a.state.gate){throw 'Guest gate not replicated'}
    } else {Send-MillKey $a 88 'Result Gate OK'}
    Send-MillKey $a 122 'Result Advance mill OK'
    Save-MillView $a turning
    $moving=$a.state
    if(!$moving.gate -or $moving.ticks -ne 60 -or !$moving.speed -or !$moving.work -or !$moving.raceG){throw 'No loaded rotor'}
    if([Math]::Abs($moving.sourceG+$moving.raceG+$moving.basinG-$original.sourceG-$original.basinG) -gt 2){throw 'Apparent volume drift'}
    Send-MillKey $a 84 'Result Collect At limit'
    if($paired) {
        Save-MillView $b turning
        foreach($field in 'id','ticks','work','raceG','speed','angle','revision') {
            if($moving[$field] -ne $b.state[$field]){throw "Guest disagrees on $field"}
        }
    }
    Save-MillView $a wheel -Clean
    [SpatialMenuProbe]::Hold((Get-MillWindow $a),68,450)
    [SpatialMenuProbe]::Hold((Get-MillWindow $a),37,230)
    Save-MillView $a oblique -Clean
    Send-MillKey $a 112 'Result Mill OK'
    Send-MillKey $a 67 'Result Brake OK'
    Send-MillKey $a 122 'Result Advance mill OK'
    Save-MillView $a braked
    if(!$a.state.brake -or $a.state.speed -ge $moving.speed){throw 'No brake response'}
    Send-MillKey $a 88 'Result Gate OK'
    foreach($n in 1..3){Send-MillKey $a 122 'Result Advance mill OK'}
    Save-MillView $a drained
    if($a.state.raceG -or $a.state.gate){throw 'Race not clear'}
    $before=$a.state
    if($paired) {
        Send-MillKey $b 84 'Result Collect OK'
        Save-MillView $b carried
        if(!$b.state.carrying){throw 'Guest pickup failed'}
        Send-MillKey $a 84 'Result Collect At limit'
        Exit-MillViewer $b
        Save-MillView $a waiting
        if(!$a.state.waiting){throw 'Missing disconnected flask'}
    }
    Send-MillKey $a 84 'Result Collect OK'
    Save-MillView $a carrying
    if(!$a.state.carrying -or $a.state.basinG -ne $before.basinG-250 -or $a.state.exportG -ne 250){throw 'Non-exclusive withdrawal'}
    Send-MillKey $a 57 'Result Cistern OK'
    Save-MillView $a cistern
    $tank=$a.state.tankG
    Send-MillKey $a 71 'Result Deliver OK'
    Save-MillView $a delivery
    if($a.state.carrying -or $a.state.tankG -ne $tank+250){throw 'Wrong workshop credit'}
    Send-MillKey $a 71 'Result Deliver At limit'
    Send-MillKey $a 112 'Result Mill OK'
    Send-MillKey $a 67 'Result Brake OK'
    Send-MillKey $a 88 'Result Gate OK'
    Send-MillKey $a 122 'Result Advance mill OK'
    Save-MillView $a saved
    $snapshot=$a.state
    Send-MillKey $a 116 'Result Save OK'
    Send-MillKey $a 122 'Result Advance mill OK'
    Save-MillView $a changed
    if($a.state.angle -eq $snapshot.angle){throw 'No physical perturbation'}
    if($paired) {
        $b=Start-MillViewer reconnect --connect
        Send-MillKey $b 112 'Result Mill OK'
        Save-MillView $b changed
        if($b.state.angle -ne $a.state.angle){throw 'Stale reconnect'}
    }
    Send-MillKey $a 120 'Generation 2'
    $viewers=@($a)
    if($paired){Wait-MillEvent $b 'Generation 2';$viewers+=$b}
    foreach($v in $viewers) {
        Send-MillKey $v 112 'Result Mill OK'
        Save-MillView $v restored
        foreach($field in $snapshot.Keys) {
            if($snapshot[$field] -ne $v.state[$field]){throw "Restore mismatch on $field"}
        }
        Send-MillKey $v 57 'Result Cistern OK'
        Save-MillView $v restoredTank
        if($v.state.tankG -ne $tank+250){throw 'Lost workshop credit on restart'}
    }
    if($paired){Exit-MillViewer $b}
    Exit-MillViewer $a
    if($service) {
        if(!$service.WaitForExit(80000) -or $service.ExitCode -ne 0){throw 'Server did not stop cleanly'}
    }
    Write-Host "$Mode watermill graphical checks passed"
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
