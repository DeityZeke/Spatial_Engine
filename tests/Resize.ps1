# Optional interactive Windows regression. Run with the game windows visible.
param([string]$Build = (Join-Path $PSScriptRoot '..\build-unified'))
$ErrorActionPreference='Stop'
if (-not ('ClearingResize' -as [type])) {
    Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class ClearingResize {
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr parent,IntPtr after,string cls,string name);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hwnd,uint message,IntPtr w,IntPtr l);
    public static IntPtr Window(uint game) {
        IntPtr h=IntPtr.Zero;
        while ((h=FindWindowEx(IntPtr.Zero,h,"SpatialClearing",null))!=IntPtr.Zero) {
            uint pid;
            GetWindowThreadProcessId(h,out pid);
            if (pid==game && IsWindowVisible(h)) return h;
        }
        return IntPtr.Zero;
    }
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int mode);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h,int x,int y,int w,int b,bool repaint);
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h,[Out]int[] rect);
    [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
    [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h,IntPtr dc);
    [DllImport("gdi32.dll")] static extern uint GetPixel(IntPtr dc,int x,int y);
    public static void Probe(IntPtr h) {
        System.Threading.Thread.Sleep(350);
        int[] rect=new int[4];
        if(!GetClientRect(h,rect) || rect[2]<=0 || rect[3]<=0) throw new Exception("Missing client");
        int black=0,total=0;
        IntPtr dc=GetDC(h);
        try {
            var t=System.Diagnostics.Stopwatch.StartNew();
            while(t.ElapsedMilliseconds<1000) {
                uint value=GetPixel(dc,rect[2]/2,rect[3]/2);
                if(value==uint.MaxValue)throw new Exception("No readable window surface");
                if(value==0)black++;
                total++;
            }
        } finally { ReleaseDC(h,dc); }
        Console.WriteLine("{0}x{1} black centre samples {2}/{3}",rect[2],rect[3],black,total);
        if(black>0)throw new Exception("Unexpected black area inside the viewport");
    }
}
'@
}
foreach ($name in 'microvoxel','traditional_3d') {
    Write-Output $name
    $flags=if ($name -eq 'microvoxel') {'--clearing'} else {'--traditional --clearing'}
    $game=Start-Process -FilePath (Join-Path $Build 'A_Simple_Little_World.exe') -ArgumentList $flags -NoNewWindow -PassThru
    $window=[IntPtr]::Zero
    try {
        for ($i=0; $i -lt 450 -and $window -eq [IntPtr]::Zero; $i++) {
            Start-Sleep -Milliseconds 100
            $window=[ClearingResize]::Window($game.Id)
            if ($game.HasExited) { throw "Startup failed for $name" }
        }
        if ($window -eq [IntPtr]::Zero) { throw "No window for $name" }
        [ClearingResize]::Probe($window)
        [void][ClearingResize]::ShowWindow($window,3)
        [ClearingResize]::Probe($window)
        [void][ClearingResize]::ShowWindow($window,9)
        foreach ($size in @(@(1050,835),@(1460,565))) {
            if (![ClearingResize]::MoveWindow($window,20,20,$size[0],$size[1],$true)) { throw "Resize failed" }
            [ClearingResize]::Probe($window)
        }
    } finally {
        if (!$game.HasExited) {
            if ($window -ne [IntPtr]::Zero) {
                [void][ClearingResize]::PostMessage($window,16,[IntPtr]::Zero,[IntPtr]::Zero)
            }
            if (!$game.WaitForExit(4000)) { $game.Kill(); throw "$name did not close" }
        }
    }
}
