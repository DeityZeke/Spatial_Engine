param([string]$Build='build-unified',[string]$Destination='',[ValidateSet('stool','mug','flower','stove')][string]$Case='stool',[switch]$Fitted,[string]$Design='',[switch]$CheckExamples)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class MakerUI {
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr wnd,int[] rect);
[DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr wnd,IntPtr after,int x,int y,int w,int height,uint flags);
[DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr wnd,int id);
[DllImport("user32.dll")] public static extern IntPtr GetLastActivePopup(IntPtr wnd);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr wnd,int[] rect);
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr wnd,IntPtr dc,uint flags);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr SendMessage(IntPtr wnd,uint msg,int w,int l);
[DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern bool PostMessage(IntPtr wnd,uint msg,int w,int l);
[DllImport("user32.dll",CharSet=CharSet.Unicode,EntryPoint="SendMessageW")] public static extern IntPtr Text(IntPtr wnd,int msg,int w,string text);
[DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowEx(IntPtr h,IntPtr after,string cls,string title);
public static bool SetWindowText(IntPtr w,string s){return Text(w,12,0,s)!=IntPtr.Zero;}
public delegate bool Callback(IntPtr hwnd, IntPtr p);
[DllImport("user32.dll")]public static extern bool EnumChildWindows(IntPtr h,Callback c, IntPtr p);
[DllImport("user32.dll")]public static extern int GetDlgCtrlID(IntPtr h);
[DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern int GetClassName(IntPtr h,System.Text.StringBuilder buf,int size);
public static IntPtr FileEdit(IntPtr d) {
    IntPtr field=IntPtr.Zero;
    EnumChildWindows(d,(h,p)=>{var s=new System.Text.StringBuilder(100);GetClassName(h,s,100);
        int id=GetDlgCtrlID(h);
        if(s.ToString()=="Edit" && (id==1001 || id==1148))field=h;
        return true;},IntPtr.Zero);return field;
}
public static bool SetFileName(IntPtr d,string path) {
   IntPtr c=FileEdit(d);return c!=IntPtr.Zero && SetWindowText(c,path);
}
[DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern bool SetDlgItemText(IntPtr wnd,int id,string text);
}
"@
[void][MakerUI]::SetProcessDPIAware()
if(!$Destination){$Destination=Join-Path $Build ('maker-'+[guid]::NewGuid())}
$dir=(New-Item -Type Directory -Path $Destination -Force).FullName
function Start-Maker([string]$file=''){
    $exe=(Resolve-Path "$Build/voxel_object.exe").Path
    if($file){$script:proc=Start-Process -FilePath $exe -ArgumentList ('"'+$file+'"') -PassThru}
    else{$script:proc=Start-Process -FilePath $exe -PassThru}
    for($i=0;$i -lt 60;$i++){
        Start-Sleep -Milliseconds 100
        $proc.Refresh()
        $script:h=$proc.MainWindowHandle
        if($h -ne [IntPtr]::Zero -and [MakerUI]::GetDlgItem($h,100) -ne [IntPtr]::Zero){break}
    }
    if([MakerUI]::GetDlgItem($h,100) -eq [IntPtr]::Zero){throw "Maker failed to launch"}
    $r=New-Object int[] 4
    if($Case -eq 'stove' -and !$Design){
        # Preserve the G1 viewport and its two pixel-to-cell picks.
        [void][MakerUI]::GetWindowRect($h,$r)
        [void][MakerUI]::SetWindowPos($h,[IntPtr]::Zero,0,0,($r[2]-$r[0]),($r[3]-$r[1]+33),6)
    }
    [void][MakerUI]::GetClientRect($h,$r)
    $script:width=$r[2];$script:height=$r[3]
    Write-Host "Window $h $width $height"
}
function Invoke-MakerButton([int]$id) {
    $b=[MakerUI]::GetDlgItem($h,$id)
    if(!$b.ToInt64()){throw "Button $id absent"}
    [void][MakerUI]::SendMessage($b,245,0,0)
}
function Invoke-MakerClick([int]$x,[int]$y) {
    $p=$x+65536*$y
    [void][MakerUI]::SendMessage($h,513,1,$p)
    [void][MakerUI]::SendMessage($h,514,0,$p)
}
function Select-MakerShape([int]$id){
    Invoke-MakerClick (47+94*($id%3)) (202+([math]::Floor($id/3)+0.5)*[math]::Floor(($height-324)/5))
}
function Select-MakerMaterial([int]$id){
    Invoke-MakerClick (12+(($id-1)%12+0.5)*[math]::Floor(($width-16)/12)) ($height-101+[math]::Floor(($id-1)/12)*38)
}
function Select-MakerProfile([int]$i,[int]$id=23){
    $b=[MakerUI]::GetDlgItem($h,$id)
    if([MakerUI]::SendMessage($b,334,$i,0).ToInt64() -ne $i){throw 'Combo'}
    [void][MakerUI]::SendMessage($h,273,(65536+$id),$b.ToInt32())
}
function Set-MakerBrush($sx,$sy,$sz,$x,$y,$z,[switch]$Preview){
    $i=100
    foreach($v in $sx,$sy,$sz,$x,$y,$z) {
        if(![MakerUI]::SetWindowText([MakerUI]::GetDlgItem($h,$i),"$v")){throw "edit $i"}
        $i++
    }
    if(!$Preview){Invoke-MakerButton 21}
}
function Save-MakerImage($name){
    Start-Sleep -Milliseconds 280
    $img=New-Object Drawing.Bitmap $width,$height
    $dc=[Drawing.Graphics]::FromImage($img)
    $hdc=$dc.GetHdc()
    [void][MakerUI]::PrintWindow($h,$hdc,1)
    $dc.ReleaseHdc($hdc);$dc.Dispose()
    $img.Save("$dir\$name.png",[Drawing.Imaging.ImageFormat]::Png)
    $img.Dispose()
}
function Move-MakerView([int]$dx,[int]$dy,[switch]$Pan){
    $msg=if($Pan){519}else{516}
    [void][MakerUI]::SendMessage($h,$msg,0,(600+65536*300))
    [void][MakerUI]::SendMessage($h,512,0,(600+$dx+65536*(300+$dy)))
    [void][MakerUI]::SendMessage($h,($msg+1),0,(600+$dx+65536*(300+$dy)))
}
function Save-MakerAsset($path){
    if(Test-Path -LiteralPath $path){throw "Output exists $path"}
    [void][MakerUI]::PostMessage([MakerUI]::GetDlgItem($h,3),245,0,0)
    for($i=0;$i -lt 60;$i++){
        Start-Sleep -Milliseconds 100
        $d=[MakerUI]::GetLastActivePopup($h)
        if($i -gt 3 -and $d -ne $h -and [MakerUI]::SetFileName($d,$path)){
            [void][MakerUI]::PostMessage($d,273,1,0)
            break
        }
    }
    for($i=0;$i -lt 80;$i++){
        Start-Sleep -Milliseconds 100
        if(Test-Path -LiteralPath $path){return}
    }
    throw 'Save dialog did not save'
}
function Close-Maker {
    [void][MakerUI]::PostMessage($h,16,0,0)
    if(!$proc.WaitForExit(4000)){throw 'Window not closed'}
}
$output=Join-Path $dir "$Case.mvx"
if($Fitted){$output=Join-Path $dir "$Case-g1.mvx"}
function Set-MakerWall([int]$n){
    if(![MakerUI]::SetWindowText([MakerUI]::GetDlgItem($h,107),"$n")){throw "wall field"}
}
if($Design){
    . (Join-Path $PSScriptRoot 'ModularMaker.ps1')
    return
}
if($Case -eq 'stove'){
    $copy=Join-Path $dir 'reference.mvx'
    Copy-Item -LiteralPath "$PSScriptRoot/../examples/Cast_iron_stove.mvx" -Destination $copy
    Start-Maker $copy
    Invoke-MakerButton 16
    Save-MakerImage 'reference-front'
    Select-MakerMaterial 11
    Invoke-MakerButton 9
    Invoke-MakerClick (141+$width/2) (168+($height-290)*.61)
    if($Fitted){Invoke-MakerClick (146+$width/2) (168+($height-290)*.61)}
    Save-MakerImage 'stove-paint'
}else{
    Start-Maker
    Invoke-MakerButton 2
}
if($Case -eq 'stool'){
    Select-MakerMaterial 18
    foreach($x in -17,12){foreach($z in -17,12){
        Set-MakerBrush 5 49 5 $x 0 $z
    }}
    Invoke-MakerButton 6
    Select-MakerMaterial 17
    foreach($x in -16,13){Set-MakerBrush 3 4 24 $x 11 -12}
    foreach($z in -16,13){Set-MakerBrush 24 4 3 -12 14 $z}
    foreach($x in -17,12){Set-MakerBrush 5 7 24 $x 42 -12}
    foreach($z in -17,12){Set-MakerBrush 24 7 5 -12 42 $z}
    Select-MakerShape 2
    $brace=1
    if($Fitted){
        # A continuous slope against both the apron and the supporting leg.
        # The original unturned single wedges only met those at an edge.
        $brace=4
        Select-MakerProfile 6
        Invoke-MakerButton 14
        Invoke-MakerButton 14
    }
    foreach($z in -16,13){Set-MakerBrush $brace $brace 3 -12 (42-$brace) $z}
    Invoke-MakerButton 13
    Invoke-MakerButton 13
    Set-MakerBrush $brace $brace 3 (12-$brace) (42-$brace) 13 -Preview
    Save-MakerImage 'stool-frame'
    Invoke-MakerButton 21
    Set-MakerBrush $brace $brace 3 (12-$brace) (42-$brace) -16
    Invoke-MakerButton 15
    Select-MakerShape 0
    if($Fitted){Select-MakerProfile 4}else{Select-MakerProfile 1}
    Select-MakerMaterial 18
    Set-MakerBrush 48 2 48 -24 49 -24
    Select-MakerMaterial 17
    Set-MakerBrush 52 4 52 -26 51 -26 -Preview
    Invoke-MakerButton 20
    Save-MakerImage 'seat-preview'
    Invoke-MakerButton 21
    Select-MakerMaterial 18
    if($Fitted){Select-MakerProfile 12}
    Set-MakerBrush 50 1 50 -25 55 -25
    Select-MakerMaterial 17
    Set-MakerBrush 48 1 48 -24 56 -24 -Preview:$Fitted
    if($Fitted){
        Invoke-MakerButton 20
        Save-MakerImage 'bevel-preview'
        Invoke-MakerButton 21
    }
    Select-MakerMaterial 11
    Select-MakerShape 1
    foreach($x in -16,13){foreach($z in -16,13){Set-MakerBrush 3 1 3 $x 57 $z}}
    Invoke-MakerButton 5
    Invoke-MakerButton 7
    Invoke-MakerButton 6
    Invoke-MakerButton 22
    Save-MakerImage 'uniform'
    Invoke-MakerButton 22
    Save-MakerImage 'varied'
}
if($Case -eq 'mug' -and $Fitted){
    Select-MakerProfile 1 24
    Select-MakerMaterial 20
    Select-MakerProfile 4
    Set-MakerBrush 21 2 21 -10 0 -10
    Select-MakerMaterial 19
    Set-MakerBrush 25 2 25 -12 2 -12
    Select-MakerProfile 5
    Set-MakerWall 2
    Set-MakerBrush 25 16 25 -12 4 -12 -Preview
    Invoke-MakerButton 20
    Save-MakerImage 'mug-fit-preview'
    Invoke-MakerButton 21
    Select-MakerMaterial 20
    Set-MakerBrush 25 2 25 -12 20 -12
    Select-MakerMaterial 19
    Set-MakerBrush 25 2 25 -12 22 -12
    Select-MakerMaterial 20
    Set-MakerBrush 25 1 25 -12 24 -12
    Invoke-MakerButton 6
    Move-MakerView 0 48
    Save-MakerImage 'mug-open'
    Invoke-MakerButton 19
    Select-MakerProfile 10
    Set-MakerWall 3
    Set-MakerBrush 9 16 3 13 5 -1 -Preview
    Invoke-MakerButton 20
    Save-MakerImage 'grip-preview'
    Invoke-MakerButton 21
}
if($Case -eq 'mug' -and !$Fitted){
    Select-MakerProfile 1 24
    Select-MakerMaterial 20
    Select-MakerProfile 1
    Set-MakerBrush 18 2 18 -9 0 -9
    Select-MakerMaterial 19
    Set-MakerBrush 22 2 22 -11 2 -11
    Select-MakerProfile 2
    Set-MakerBrush 22 15 22 -11 4 -11
    Select-MakerMaterial 20
    Set-MakerBrush 22 2 22 -11 19 -11
    Select-MakerMaterial 19
    Set-MakerBrush 22 2 22 -11 21 -11
    Select-MakerMaterial 20
    Set-MakerBrush 22 1 22 -11 23 -11
    Invoke-MakerButton 6
    Move-MakerView 0 45
    Save-MakerImage 'mug-open'
    Invoke-MakerButton 19
    Select-MakerProfile 0
    Set-MakerBrush 6 3 4 11 5 -2
    Set-MakerBrush 6 3 4 11 17 -2
    Set-MakerBrush 3 11 4 16 7 -2
    Select-MakerShape 5
    Set-MakerBrush 1 1 4 17 18 -2
    Set-MakerBrush 1 1 4 17 19 -2
    Invoke-MakerButton 14
    Invoke-MakerButton 14
    Invoke-MakerButton 14
    Set-MakerBrush 1 1 4 17 6 -2
    Set-MakerBrush 1 1 4 17 5 -2
    Select-MakerShape 2
    Invoke-MakerButton 15
    Set-MakerBrush 1 1 4 15 8 -2
    Invoke-MakerButton 12
    Invoke-MakerButton 12
    Set-MakerBrush 1 1 4 15 16 -2
}
if($Case -eq 'flower' -and $Fitted){
    Select-MakerProfile 1 24
    Select-MakerMaterial 20
    Select-MakerProfile 4
    Set-MakerBrush 11 2 11 -5 0 -5
    Select-MakerMaterial 19
    Set-MakerBrush 13 6 13 -6 2 -6
    Select-MakerMaterial 20
    Set-MakerBrush 15 2 15 -7 8 -7
    Select-MakerMaterial 18
    Set-MakerBrush 13 1 13 -6 10 -6
    Select-MakerMaterial 21
    Select-MakerProfile 9
    Set-MakerWall 2
    Set-MakerBrush 7 39 2 -3 11 0 -Preview
    Invoke-MakerButton 20
    Save-MakerImage 'stem-preview'
    Invoke-MakerButton 21
    Select-MakerMaterial 22
    Select-MakerProfile 8
    Set-MakerBrush 16 1 7 -2 20 -3
    Set-MakerBrush 16 1 7 -14 34 -3
    Invoke-MakerButton 6
    Save-MakerImage 'flower-leaves'
    Select-MakerProfile 4
    Select-MakerMaterial 21
    Set-MakerBrush 7 2 7 -3 49 -3
    Select-MakerMaterial 23
    Select-MakerProfile 8
    foreach($x in -12,2){Set-MakerBrush 11 1 5 $x 51 -2}
    Invoke-MakerButton 13
    foreach($z in -12,2){Set-MakerBrush 5 1 11 -2 51 $z}
    Invoke-MakerButton 15
    Select-MakerProfile 11
    Set-MakerWall 5
    foreach($p in @(@(1,1),@(1,-8),@(-8,-8),@(-8,1))){
        Set-MakerBrush 9 1 9 $p[0] 52 $p[1]
        Invoke-MakerButton 13
    }
    Select-MakerProfile 4
    Select-MakerMaterial 24
    Set-MakerBrush 7 2 7 -3 51 -3
    Select-MakerMaterial 15
    Set-MakerBrush 5 1 5 -2 53 -2
}
if($Case -eq 'flower' -and !$Fitted){
    Select-MakerProfile 1 24
    Select-MakerMaterial 20
    Select-MakerProfile 1
    Set-MakerBrush 11 2 11 -5 0 -5
    Select-MakerMaterial 19
    Set-MakerBrush 13 6 13 -6 2 -6
    Select-MakerMaterial 20
    Set-MakerBrush 15 2 15 -7 8 -7
    Select-MakerMaterial 18
    Set-MakerBrush 13 1 13 -6 10 -6
    Select-MakerMaterial 21
    Set-MakerBrush 3 39 3 -1 11 -1
    Select-MakerMaterial 22
    Select-MakerShape 2
    for($i=0;$i -lt 10;$i++){
        $w=[math]::Min(3,[math]::Min($i,9-$i))
        Set-MakerBrush 1 1 (1+2*$w) (2+$i) (20+[math]::Floor($i/2)) (-$w)
    }
    Invoke-MakerButton 13
    Invoke-MakerButton 13
    for($i=0;$i -lt 11;$i++){
        $w=[math]::Min(3,[math]::Min($i,10-$i))
        Set-MakerBrush 1 1 (1+2*$w) (-2-$i) (32+[math]::Floor($i/2)) (-$w)
    }
    Invoke-MakerButton 6
    Save-MakerImage 'flower-leaves'
    Select-MakerShape 0
    Select-MakerProfile 3
    Select-MakerMaterial 21
    Set-MakerBrush 9 5 9 -4 47 -4
    Select-MakerMaterial 23
    foreach($x in -9,3){Set-MakerBrush 7 2 5 $x 51 -2}
    foreach($z in -9,3){Set-MakerBrush 5 2 7 -2 51 $z}
    foreach($x in -7,3){foreach($z in -7,3){Set-MakerBrush 5 2 5 $x 52 $z}}
    Select-MakerMaterial 24
    Set-MakerBrush 7 5 7 -3 51 -3
    Select-MakerMaterial 15
    Select-MakerShape 1
    Set-MakerBrush 3 1 3 -1 56 -1
}
Invoke-MakerButton 6
Save-MakerImage "$Case-final"
Save-MakerAsset $output
Close-Maker
& "$Build/voxel_object.exe" $output --check
if($LASTEXITCODE){throw "Bad asset"}
Start-Maker $output
Move-MakerView 118 0
Save-MakerImage "$Case-reopened"
Move-MakerView 0 60
Move-MakerView 31 -5 -Pan
Save-MakerImage "$Case-high"
Close-Maker
