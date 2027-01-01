# Optional VIEW-02 desktop replay. Keep the game window visible and unobscured.
param([string]$Build = (Join-Path $PSScriptRoot '..\build-unified'))
$ErrorActionPreference = 'Stop'
$Build = (Resolve-Path -LiteralPath $Build).Path
$root = Join-Path $Build ('survey-resize-'+[guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
Write-Output "Isolated replay in $root"
if (-not ('SurveyWindow' -as [type])) {
Add-Type @'
using System;
using System.IO;
using System.Runtime.InteropServices;
public static class SurveyWindow {
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr parent,IntPtr after,string cls,string name);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h,uint msg,IntPtr key,IntPtr flags);
    [DllImport("user32.dll")] public static extern bool ShowWindowAsync(IntPtr h,int mode);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsZoomed(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h,int x,int y,int w,int b,bool repaint);
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h,[Out]int[] rect);
    [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
    [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr h,[In,Out]int[] point);
    [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h,IntPtr dc);
    [DllImport("gdi32.dll")] static extern uint GetPixel(IntPtr dc,int x,int y);
    public static IntPtr Find(uint id) {
        IntPtr h=IntPtr.Zero;
        while ((h=FindWindowEx(IntPtr.Zero,h,"SpatialClearing",null))!=IntPtr.Zero) {
            uint pid;
            GetWindowThreadProcessId(h,out pid);
            if (pid==id && IsWindowVisible(h)) return h;
        }
        return IntPtr.Zero;
    }
    public static void Key(IntPtr h,int k) {
        if(!PostMessage(h,256,(IntPtr)k,IntPtr.Zero) || !PostMessage(h,257,(IntPtr)k,IntPtr.Zero))
            throw new Exception("Key delivery failed");
    }
    // Compare a grid on the actual displayed viewport to the unscaled readback.
    // Both bilinear and nearest-neighbour scaling can move edges by a pixel.
    public static int[] Probe(IntPtr h,string file) {
        var ppm=File.ReadAllBytes(file);
        byte[] header=System.Text.Encoding.ASCII.GetBytes("P6\n1920 1080\n255\n");
        for(int i=0;i<header.Length;i++)if(ppm[i]!=header[i])throw new Exception("Bad PPM header");
        int[] rect=new int[4];
        if(!GetClientRect(h,rect) || rect[2]<16 || rect[3]<9)throw new Exception("Empty client area");
        int w=rect[2],b=rect[3],vw=Math.Min(w,b*16/9),vh=vw*9/16,left=(w-vw)/2,top=(b-vh)/2;
        int error=0,bars=0;
        var origin=new int[2];
        if (!ClientToScreen(h,origin))throw new Exception("Could not locate client");
        IntPtr dc=GetDC(IntPtr.Zero);
        try {
            for(int j=0;j<5;j++)for(int i=0;i<9;i++) {
                int x=(2*i+1)*vw/18,y=(2*j+1)*vh/10;
                uint rgb=GetPixel(dc,origin[0]+x+left,origin[1]+y+top);
                if(rgb==uint.MaxValue || rgb==0)throw new Exception("Blank or unreadable viewport sample "+x+","+y+" client "+w+"x"+b);
                int p=header.Length+3*((2*x+1)*960/vw+1920*((2*y+1)*540/vh));
                for(int c=0;c<3;c++)error+=Math.Abs((int)((rgb>>(8*c))&255)-ppm[p+c]);
            }
            if(left>=8 || top>=8)for(int i=1;i<=3;i++)for(int edge=0;edge<2;edge++) {
                int x=left>=8 ? (edge==0 ? left/2 : w-1-left/2) : w*i/4;
                int y=top>=8 ? (edge==0 ? top/2 : b-1-top/2) : b*i/4;
                if(GetPixel(dc,origin[0]+x,origin[1]+y)!=0)throw new Exception("Expected black letterbox bar");
                bars++;
            }
        } finally { ReleaseDC(IntPtr.Zero,dc); }
        return new int[]{w,b,vw,vh,error,bars};
    }
}
'@
}
function Wait-SurveyCondition([scriptblock]$Condition,[string]$Description) {
    $timer=[Diagnostics.Stopwatch]::StartNew()
    while (-not (& $Condition)) {
        if ($game.HasExited -or $timer.Elapsed.TotalSeconds -gt 35) {
            throw "$label failed waiting for $Description"
        }
        Start-Sleep -Milliseconds 50
    }
}
function Send-SurveyKeys([int[]]$Keys) {
    foreach ($key in $Keys) { [SurveyWindow]::Key($window,$key) }
}
function Get-SurveySave([string]$Name) {
    $time=[IO.File]::GetLastWriteTimeUtc($slot)
    Send-SurveyKeys 116 # F5 publishes by atomic replacement.
    Wait-SurveyCondition { [IO.File]::GetLastWriteTimeUtc($slot) -ne $time } 'fresh checkpoint'
    $path=Join-Path $dir "$Name.srv"
    Copy-Item -LiteralPath $slot -Destination $path
    $bytes=[IO.File]::ReadAllBytes($path)
    if ([Text.Encoding]::ASCII.GetString($bytes,0,4) -ne 'SRVB' -or !($bytes[8] -band 1)) {
        throw "$label expected a paused regional survey"
    }
    return (Get-FileHash -LiteralPath $path).Hash
}
function Get-SurveyFrame {
    $count=[IO.Directory]::GetFiles($dir,'capture-*.ppm').Length
    Send-SurveyKeys 123
    Wait-SurveyCondition { [IO.Directory]::GetFiles($dir,'capture-*.ppm').Length -gt $count } 'new F12 capture'
    $file=Get-ChildItem -LiteralPath $dir -Filter 'capture-*.ppm' | Sort-Object Name | Select-Object -Last 1
    Wait-SurveyCondition { $file.Refresh(); $file.Length -eq 6220817 } 'complete P6 image'
    return $file.FullName
}
function Test-SurveyPoint([string]$Name) {
    # Let the desktop compositor settle after a window state change.
    Start-Sleep -Milliseconds 400
    $frame=Get-SurveyFrame
    $hash=(Get-FileHash -LiteralPath $frame).Hash
    $save=Get-SurveySave $Name
    if ($save -ne $initial) { throw "$label $Name changed the paused checkpoint" }
    if (!$frames.ContainsKey($client)) { $frames[$client]=$hash }
    if ($frames[$client] -ne $hash) { throw "$label $Name changed the fixed view" }
    $sample=[SurveyWindow]::Probe($window,$frame)
    $mae=[math]::Round($sample[4]/135,3)
    if ($mae -gt 12) { throw "$label $Name display differs from capture by $mae per channel" }
    if (($Name -eq 'tall' -and $sample[3] -ge $sample[1]) -or
        ($Name -eq 'wide' -and $sample[2] -ge $sample[0])) { throw "Wrong viewport aspect for $Name" }
    $rows.Add([pscustomobject]@{
        client=$client; presentation=$mode; phase=$Name; width=$sample[0]; height=$sample[1]
        viewport_width=$sample[2]; viewport_height=$sample[3]; mean_abs_error=$mae; bar_samples=$sample[5]
        ppm_sha256=$hash; srv_sha256=$save
    })
    Write-Output "$label $Name $($sample[0])x$($sample[1]) mean RGB error $mae"
}

$frames=@{}
$initial=$null
$stepped=$null
$rows=[Collections.Generic.List[object]]::new()
foreach ($client in 'microvoxel','traditional_3d') {
    foreach ($mode in 'cpu','gpu') {
        $label="$client-$mode"
        $dir=Join-Path $root $label
        [void][IO.Directory]::CreateDirectory((Join-Path $dir Terrain))
        $slot=Join-Path $dir $(if ($client -eq 'microvoxel') {'Terrain\grid.srv'} else {'Terrain\mesh.srv'})
        foreach ($binary in 'A_Simple_Little_World.exe','terrain.spv') {
            Copy-Item -LiteralPath (Join-Path $Build $binary) -Destination $dir
        }
        $flags=if ($client -eq 'microvoxel') {'--terrain'} else {'--traditional --terrain'}
        $start=[Diagnostics.ProcessStartInfo]::new((Join-Path $dir 'A_Simple_Little_World.exe'),$flags)
        $start.WorkingDirectory=$dir
        $start.UseShellExecute=$false
        $start.CreateNoWindow=$true
        foreach ($key in @($start.EnvironmentVariables.Keys)) {
            if ($key -like 'SPATIAL_*' -or $key -like 'ASLW_*') { $start.EnvironmentVariables.Remove($key) }
        }
        $start.EnvironmentVariables['SPATIAL_PRESENT']=$mode
        $start.EnvironmentVariables['SPATIAL_SAVE_DIR']=$dir
        $start.EnvironmentVariables['SPATIAL_REGION_SEED']='3701'
        if ($initial) { Copy-Item -LiteralPath $fixture -Destination $slot }
        $game=[Diagnostics.Process]::Start($start)
        try {
            Wait-SurveyCondition { [SurveyWindow]::Find($game.Id) -ne [IntPtr]::Zero } 'visible game'
            $window=[SurveyWindow]::Find($game.Id)
            Send-SurveyKeys 78,72 # N single-steps and pauses. H hides the HUD.
            if (!$initial) {
                # J / F / O / Tab. Feed Reed Hollow for 120 s and observe High Tarns.
                Send-SurveyKeys 74,70,79,9
                $initial=Get-SurveySave 'fixture'
                $fixture=Join-Path $dir 'fixture.srv'
            }
            Send-SurveyKeys 120 # Every process reads the same paused F9 save.
            Test-SurveyPoint 'reference'
            if ($mode -eq 'gpu') {
                [void][SurveyWindow]::ShowWindowAsync($window,3)
                Wait-SurveyCondition { [SurveyWindow]::IsZoomed($window) } 'maximize'
                Test-SurveyPoint 'maximized'
                [void][SurveyWindow]::ShowWindowAsync($window,9)
                Wait-SurveyCondition { ![SurveyWindow]::IsZoomed($window) } 'normal size'
                foreach ($size in @(@('tall',820,740),@('wide',1160,480))) {
                    if (![SurveyWindow]::MoveWindow($window,12,12,$size[1],$size[2],$true)) { throw 'Resize failed' }
                    Test-SurveyPoint $size[0]
                }
                [void][SurveyWindow]::ShowWindowAsync($window,6)
                Wait-SurveyCondition { [SurveyWindow]::IsIconic($window) } 'minimize'
                Start-Sleep -Milliseconds 300
                [void][SurveyWindow]::ShowWindowAsync($window,9)
                Wait-SurveyCondition { ![SurveyWindow]::IsIconic($window) } 'restore'
                Test-SurveyPoint 'restored'
            }
            Send-SurveyKeys 74
            if ((Get-FileHash -LiteralPath (Get-SurveyFrame)).Hash -eq $frames[$client]) {
                throw 'Moving the camera did not change the frame'
            }
            Send-SurveyKeys 120
            Test-SurveyPoint 'reloaded'
            Send-SurveyKeys 78,78,78,78,78,78
            $advanced=Get-SurveySave 'stepped'
            if ($advanced -eq $initial) { throw 'Manual simulation ticks had no effect' }
            if (!$stepped) { $stepped=$advanced }
            if ($advanced -ne $stepped) { throw "$label simulation after six steps diverged" }
        } finally {
            if (!$game.HasExited) {
                [void]$game.CloseMainWindow()
                if (!$game.WaitForExit(8000)) { $game.Kill(); throw "$label did not close" }
            }
            if ($game.ExitCode -ne 0) { throw "$label exited with $($game.ExitCode)" }
            $game.Dispose()
        }
    }
}
$rows | Export-Csv -LiteralPath (Join-Path $root 'frames.csv') -NoTypeInformation
Write-Output "Passed $($rows.Count) fixed views. Save $initial. After six steps $stepped."
