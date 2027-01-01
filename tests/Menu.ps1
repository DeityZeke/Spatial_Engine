# Interactive Windows desktop smoke test. Uses OS messages against the shipping
# windows and reads opt-in trace markers. All settings, worlds and captures are
# private to this invocation. Run serially with other desktop workloads.
param(
    [string]$Game = (Join-Path $PSScriptRoot '..\build-unified\A_Simple_Little_World.exe'),
    [switch]$AllStations,
    [switch]$AllComparisons,
    [switch]$AllChecks,
    [switch]$FailureChecks,
    [switch]$Traditional
)
$ErrorActionPreference='Stop'
$Game=(Resolve-Path -LiteralPath $Game).Path
$folder=Join-Path (Split-Path $Game) ("menu-"+[Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $folder | Out-Null
"Desktop artifacts in $folder"
. (Join-Path $PSScriptRoot 'DesktopProbe.ps1')
$log=Join-Path $folder 'client.log'
$script:offset=0
$script:items=@()
function Wait-SpatialMarker([string]$pattern) {
    $deadline=[DateTime]::UtcNow.AddSeconds(60)
    do {
        $lines=@(Get-Content -LiteralPath $log)
        while($script:offset -lt $lines.Count) {
            $line=$lines[$script:offset++]
            if($line.StartsWith('UI Items|')){$script:items=$line.Substring(9).Split('|')}
            if($line -match "^UI $pattern$"){return}
            if($line -eq 'UI Session ended'){throw "Session ended awaiting $pattern"}
            if($line -eq 'UI Check failed'){throw "Diagnostic failed awaiting $pattern"}
            if($line -eq 'UI Private pause advanced'){throw 'Authoritative step advanced during private pause'}
        }
        if($client.HasExited){throw "Game exited with code $($client.ExitCode) awaiting $pattern"}
        Start-Sleep -Milliseconds 25
    } while([DateTime]::UtcNow -lt $deadline)
    throw "Timed out waiting for $pattern"
}
function Find-SpatialWindow([string]$kind) {
    $deadline=[DateTime]::UtcNow.AddSeconds(10)
    do {
        $window=[SpatialMenuProbe]::Find($client.Id,$kind)
        if($window -ne [IntPtr]::Zero){return $window}
        Start-Sleep -Milliseconds 25
    } while([DateTime]::UtcNow -lt $deadline)
    throw "Waiting for $kind"
}
function Send-SpatialKey([int]$key,[string]$marker) {
    [SpatialMenuProbe]::Key((Find-SpatialWindow 'SpatialClearing'),$key)
    if($marker){Wait-SpatialMarker $marker}
}
function Send-MenuKeys([int[]]$keys,[string]$marker) {
    $window=Find-SpatialWindow 'SpatialFrontEnd'
    foreach($key in $keys){[SpatialMenuProbe]::Key($window,$key)}
    if($marker){Wait-SpatialMarker $marker}
}
function Select-SpatialItem([string]$label,[string]$marker) {
    $index=[array]::IndexOf($script:items,$label)
    if($index -lt 0){throw "Missing menu entry $label in $script:items"}
    Send-MenuKeys (@(36)+(@(40)*$index)+@(13)) $marker
}
function Save-SpatialMenu([string]$name) {
    [SpatialMenuProbe]::Capture((Find-SpatialWindow 'SpatialFrontEnd'),(Join-Path $folder "$name.png"))
}
function Save-SpatialGame([string]$name) {
    Send-SpatialKey 123 'Captured'
    $files=@(Get-ChildItem -LiteralPath $folder -Filter 'capture-*.ppm')
    if($files.Count -ne 1 -or $files[0].Length -lt 1000000){throw "Invalid frame for $name"}
    Rename-Item -LiteralPath $files[0].FullName -NewName "$name.ppm"
}
function Invoke-ComparisonInput([string]$name) {
    # Keys sent after the first real Vulkan frame. This checks the input
    # paths and frame production. Numerical tests check the outcomes.
    $keys=switch($name) {
        'Riverlands survey' {192;77}
        'Dry formations' {54;70}
        'Natural water' {57;70}
        'Asset inspection' {66}
        'Stove yard' {88}
        'Masonry arch' {52;88}
        'Sculpted oak' {52;88}
        'Oak control' {52;88}
        'Woodland clearing' {70}
        'Twenty houses' {79}
        'Modular cabin' {117}
        'Modular village' {112}
        'Night lighting' {122}
        'Removable wall' {32;80}
        'Atmosphere comparison' {81}
        'Chimney draft' {50}
        'Wood fire' {77}
        'Two cabins on a ridge' {88}
        'Hot block' {80;88}
        'Heat array' {86}
        'Cast-iron range' {70}
        'Impact and fracture' {53;74;80}
        'Water counterweight' {48;80;32}
        default {80}
    }
    foreach($key in $keys){Send-SpatialKey $key}
    Start-Sleep -Milliseconds 125
}
# Hold an unused port without listening. A failed join must never create a host.
$socket=[Net.Sockets.Socket]::new('InterNetwork','Stream','Tcp')
$socket.Bind([Net.IPEndPoint]::new([Net.IPAddress]::Loopback,0))
$old=@{}
try {
    $legacy=Join-Path $folder 'legacy-root'
    $options=@{ASLW_UI_TRACE='1';ASLW_SAVE_DIR=$folder;SPATIAL_SAVE_DIR=$legacy;ASLW_CAPTURE_DIR=$folder}
    foreach($key in $options.Keys) {
        $old[$key]=[Environment]::GetEnvironmentVariable($key)
        [Environment]::SetEnvironmentVariable($key,$options[$key])
    }
    $start=@{FilePath=$Game;WorkingDirectory=$folder;PassThru=$true;RedirectStandardOutput=$log;
             RedirectStandardError=(Join-Path $folder 'errors.log')}
    if($Traditional){$start.ArgumentList='--traditional'}
    # The visible window is the subject of this desktop test.
    $client=Start-Process @start
    # Cache the handle while the process is alive. Windows PowerShell may
    # otherwise return a null ExitCode after a successful WaitForExit.
    $null=$client.Handle
    Wait-SpatialMarker 'Title'
    Save-SpatialMenu 'title'
    [SpatialMenuProbe]::Click((Find-SpatialWindow 'SpatialFrontEnd'),210,458)
    Wait-SpatialMarker 'Settings'
    Send-MenuKeys @(36,13) 'Settings'
    Save-SpatialMenu 'settings'
    if((Get-Content -LiteralPath (Join-Path $folder 'client.ini')) -notmatch '^1 1 2 0 1'){throw 'Settings did not persist'}
    Send-MenuKeys @(27) 'Title'
    Select-SpatialItem 'Multiplayer' 'Multiplayer'
    [SpatialMenuProbe]::Click((Find-SpatialWindow 'SpatialFrontEnd'),210,256)
    Send-MenuKeys @(48) 'Multiplayer'
    if($script:items[1] -notmatch '^Port\s+0$'){throw 'Clicking Port did not give it focus'}
    Send-MenuKeys @(13) 'Multiplayer'
    Send-MenuKeys @(13) 'Multiplayer'
    Save-SpatialMenu 'invalid-port'
    foreach($digit in $socket.LocalEndPoint.Port.ToString().ToCharArray()){Send-MenuKeys @([int]$digit) 'Multiplayer'}
    Send-MenuKeys @(13) 'Multiplayer'
    Save-SpatialMenu 'connect'
    # Desktop pointer motion while saving the screenshot can change the
    # hovered row. Select the named action again before submitting.
    Select-SpatialItem 'Connect' 'Session ended'
    Save-SpatialMenu 'failure'
    Send-MenuKeys @(13) 'Title'
    if($FailureChecks) {
        Select-SpatialItem 'Single Player' 'Please wait'
        Send-MenuKeys @(27) 'Title'
        Save-SpatialMenu 'cancelled'
    }
    Select-SpatialItem 'Single Player' '--embedded'
    Save-SpatialGame 'riverlands'
    Send-SpatialKey 120 'Result Load Failed'
    Send-SpatialKey 88 'Result Dig OK'
    Send-SpatialKey 82 'Result Restore OK'
    Send-SpatialKey 27 'Paused'
    Save-SpatialMenu 'pause'
    Wait-SpatialMarker 'Private pause held'
    Select-SpatialItem 'Save' 'Result Save OK'
    Send-SpatialKey 121 'World Laboratory'
    Save-SpatialMenu 'browser'
    foreach($letter in 'HYD03'.ToCharArray()){Send-MenuKeys @([int]$letter) 'Find an experiment'}
    if('Delayed waterwheel' -notin $script:items -or 'Waterwheel' -notin $script:items){throw 'Search missed a hydraulic fixture'}
    Save-SpatialMenu 'search'
    Send-MenuKeys @(27) 'World Laboratory'
    foreach($letter in 'SND03'.ToCharArray()){Send-MenuKeys @([int]$letter) 'Find an experiment'}
    if($script:items[0] -ne 'Pan on hot iron'){throw 'Search missed the bounded sound experiment'}
    Save-SpatialMenu 'sound-guide'
    Send-MenuKeys @(27) 'World Laboratory'
    $sections=@($script:items | Where-Object {$_ -notin 'Back','Local comparisons','Riverlands','Technical checks'})
    if(!$AllStations){$sections=@($sections[0])}
    foreach($section in $sections) {
        Select-SpatialItem $section ([regex]::Escape($section))
        $trials=@($script:items | Where-Object {$_ -ne 'Back'})
        if(!$AllStations){$trials=@($trials[0])}
        foreach($trial in $trials) {
            if($trial -ne $trials[0]){Select-SpatialItem $section ([regex]::Escape($section))}
            Select-SpatialItem $trial ('Station '+[regex]::Escape($trial))
            Send-SpatialKey 32 'Result Experiment OK'
            if($trial -in 'Delayed waterwheel','Breathing height','Copper stack','Gravity feed',
                           'Pan on hot iron','Listen to the hearth','Survey picking','Panel box and flue',
                           'Retained peg crossings','Nearest known surface','Stove surface patches',
                           'Modular cabin openings','Cast iron probe'){
                Send-SpatialKey 86 'Result Experiment OK'
            }
            if($trial -in 'Movable wall','Copper stack','Oak and shavings','Inclined beds','Shared stove stock',
                           'Heated panel exchange','Masonry relief','Stove surface patches'){
                Send-SpatialKey 88 'Result Experiment OK'
            }
            if($trial -eq 'Oak and shavings'){Send-SpatialKey 89 'Result Experiment OK'}
            # Let the instruments show an initial response in the gallery.
            # Receipts above, not this delay, determine command success.
            Start-Sleep -Milliseconds 250
            Save-SpatialGame ('station-'+($trial -replace '\W','-'))
            Send-SpatialKey 8 'Result Experiment OK'
            Send-SpatialKey 121 'World Laboratory'
            if($trial -eq 'Delayed waterwheel') {
                Select-SpatialItem 'Riverlands' 'Riverlands'
                Select-SpatialItem 'Oak' 'Result Oak OK'
                Send-SpatialKey 51 'Result River OK'
                Send-SpatialKey 52 'Result View OK'
                Send-SpatialKey 121 'World Laboratory'
            }
        }
        "Visited $($trials.Count) stations in $section"
    }
    if($AllChecks) {
        Select-SpatialItem 'Technical checks' 'Technical checks'
        $checks=@($script:items | Where-Object {$_ -ne 'Back'})
        foreach($check in $checks) {
            Select-SpatialItem $check ('Completed '+[regex]::Escape($check))
            Save-SpatialMenu ('diagnostic-'+($check -replace '\W','-'))
            Send-MenuKeys @(27) 'Technical checks'
        }
        "Completed $($checks.Count) diagnostics"
        Send-MenuKeys @(27) 'World Laboratory'
    }
    Select-SpatialItem 'Local comparisons' 'Local comparisons'
    $groups=@($script:items | Where-Object {$_ -ne 'Back'})
    if(!$AllComparisons){$groups=@('Heat and phase')}
    foreach($group in $groups) {
        Select-SpatialItem $group ([regex]::Escape($group))
        $routes=@($script:items | Where-Object {$_ -ne 'Back'})
        if(!$AllComparisons){$routes=@('Hot block')}
        foreach($route in $routes) {
            if($route -ne $routes[0]){Select-SpatialItem $group ([regex]::Escape($group))}
            Select-SpatialItem $route '\-\-[a-z0-9-]+'
            Invoke-ComparisonInput $route
            Save-SpatialGame ('local-'+($route -replace '\W','-'))
            Send-SpatialKey 121 'World Laboratory'
            Select-SpatialItem 'Local comparisons' 'Local comparisons'
        }
        "Opened $($routes.Count) comparisons in $group"
    }
    Send-MenuKeys @(27) 'World Laboratory'
    Select-SpatialItem 'Return to Riverlands' '--embedded'
    Send-SpatialKey 49 'Result Plot OK'
    Send-SpatialKey 120 'Generation 2'
    Send-SpatialKey 27 'Paused'
    Select-SpatialItem 'Main menu' 'Title'
    Select-SpatialItem 'Single Player' '--embedded'
    Send-SpatialKey 27 'Paused'
    Select-SpatialItem 'Exit'
    if(!$client.WaitForExit(15000)){throw 'Application failed to exit'}
    if($client.ExitCode -ne 0){throw "Unexpected exit code $($client.ExitCode)"}
    if(Test-Path -LiteralPath $legacy){throw 'The legacy setting overrode ASLW_SAVE_DIR'}
    if($FailureChecks) {
        # A separate binary with no shaders and a malformed, disposable save.
        $probe=New-Item -ItemType Directory -Path (Join-Path $folder 'failure-probes')
        $env:ASLW_SAVE_DIR=$env:SPATIAL_SAVE_DIR=$probe.FullName
        $start.FilePath=(Copy-Item -LiteralPath $Game -Destination $probe -PassThru).FullName
        $start.WorkingDirectory=$probe.FullName
        $terrain=New-Item -ItemType Directory -Path (Join-Path $probe 'Terrain')
        $bad=Join-Path $terrain 'shared-grid.srv'
        [IO.File]::WriteAllBytes($bad,[byte[]](1,2,3,4))
        $digest=(Get-FileHash -LiteralPath $bad).Hash
        foreach($case in 'invalid-save','missing-shader') {
            $log=$start.RedirectStandardOutput=Join-Path $probe "$case.log"
            $start.RedirectStandardError=Join-Path $probe "$case.err"
            $start.ArgumentList=if($case -eq 'invalid-save'){'--resume'}else{'--embedded'}
            $script:offset=0
            $client=Start-Process @start
            $null=$client.Handle
            Wait-SpatialMarker 'Session ended'
            Save-SpatialMenu $case
            Select-SpatialItem 'Main menu' 'Title'
            Select-SpatialItem 'Exit'
            if(!$client.WaitForExit(15000) -or $client.ExitCode -ne 0){throw "Failed to exit $case"}
        }
        if((Get-FileHash -LiteralPath $bad).Hash -ne $digest){throw 'Malformed save changed'}
        'Cancellation and isolated failure paths passed'
    }
    'Menu lifecycle passed'
} finally {
    $socket.Dispose()
    foreach($key in $old.Keys){[Environment]::SetEnvironmentVariable($key,$old[$key])}
    if($client -and !$client.WaitForExit(1000)) {
        try {$client.Kill()} catch {if(!$client.HasExited){throw}}
        $client.WaitForExit()
    }
}
