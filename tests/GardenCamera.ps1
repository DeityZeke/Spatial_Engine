# Exercise Studio mouse messages, camera shortcuts and flight keys.
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class GardenPointer {
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr w,int m,IntPtr key,IntPtr lp);
    public static void Look(IntPtr w){
        var start=(IntPtr)(410+(340<<16));
        var end=(IntPtr)(374+(322<<16));
        if(!PostMessage(w,513,(IntPtr)1,start) || !PostMessage(w,512,(IntPtr)1,end)
           || !PostMessage(w,514,IntPtr.Zero,end)) throw new Exception("Drag failed");
    }
    public static void Wheel(IntPtr w){
        if(!PostMessage(w,522,(IntPtr)(240<<16),IntPtr.Zero)) throw new Exception("Scroll failed");
    }
}
"@
$win=Get-MillWindow $a
Save-MillView $a grove
Send-CrownKey 112
Save-MillView $a tools
Send-CrownKey 112
Send-CrownKey 36
Show-Crown oak
Send-CrownKey 118
$recipe="$($a.dir)/Studio/garden.flora"
$hash=(Get-FileHash $recipe).Hash
Send-CrownKey 32
Save-MillView $a flying
[SpatialMenuProbe]::Hold($win,87,690)
Show-Crown forward
[SpatialMenuProbe]::Hold($win,68,370)
[SpatialMenuProbe]::Hold($win,69,215)
Show-Crown moved
[GardenPointer]::Look($win)
Show-Crown turned
[GardenPointer]::Wheel($win)
Show-Crown closer
[SpatialMenuProbe]::Hold($win,81,225)
[SpatialMenuProbe]::Hold($win,38,150)
Show-Crown adjusted
Send-CrownKey 32
Show-Crown pinned
Send-CrownKey 118
if((Get-FileHash $recipe).Hash -ne $hash){throw 'Flying altered the recipe'}
Send-CrownKey 36
Show-Crown home
Send-CrownKey 32
Send-CrownKey 9
Show-Crown pine
Send-CrownKey 9
Show-Crown birch
Send-CrownKey 67
Save-MillView $a detail
function Get-GardenFrameHash($name){
    (Get-FileHash "$($a.dir)/$name.ppm").Hash
}
if((Get-GardenFrameHash oak) -ne (Get-GardenFrameHash home)){throw 'Home did not reframe the oak'}
if((Get-GardenFrameHash adjusted) -ne (Get-GardenFrameHash pinned)){throw 'Space moved the camera'}
$views='oak','forward','moved','turned','closer','adjusted','pine','birch'
if(@($views|ForEach-Object {Get-GardenFrameHash $_}|Sort-Object -Unique).Count -ne $views.Count){
    throw 'Expected distinct camera views'
}
Send-CrownKey 86
