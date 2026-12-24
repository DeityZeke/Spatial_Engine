# Optional independent comparison after building the asset_check target.
# Run in Windows PowerShell from the source tree. Only execute the pinned archive.
param([string]$Bin = "build", [string]$Edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$archive = Join-Path $root 'docs/research/Microvoxel_Field_Lab_v0.13.html'
if ((Get-FileHash -LiteralPath $archive).Hash -ne '4E1AF552E1613B77938D219CAC52D009DE3765E9E6C27BFFA1737FF000614161') {
    throw "Expected the pinned Field Lab v0.13 archive"
}
$binPath = (Resolve-Path -LiteralPath $Bin).Path
$source = [IO.File]::ReadAllText($archive)
$stove = [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $root 'examples/Cast_iron_stove.mvx')))
# Keep Field Lab's native surface extraction and camera. Override only the
# test scene, framing, sampling and display settings in a temporary copy.
$init = @'
if(gl)initGL();
$('scene').value='court'; $('lod').value='0'; $('context').checked=false;
$('fov').value='58'; $('debug').value='2';
if (TEST_GALLERY) {
    let meta={version:1,name:"Gallery",voxelSize:0.1,palette:[{name:"Empty",color:"#000000"},{name:"Brass",color:"#bfaf77"}],pivot:{position:[0,0,0],orientationEulerXYZDegrees:[0,0,0]},chunkSize:16,chunkCount:6,shapeLibrary:"microvoxel-studio-v2",orientationLibrary:"cube-rotations-bfs-xyz-v1",mode:"full"};
    let h2=new TextEncoder().encode(JSON.stringify(meta)),buf2=new ArrayBuffer(8+h2.length+6*(17+4*4096)),dv2=new DataView(buf2);dv2.setUint32(0,0x4d565831);dv2.setUint32(4,h2.length,true);new Uint8Array(buf2,8,h2.length).set(h2);
    for(let c=0;c<6;c++){let b=8+h2.length+c*(17+4*4096);dv2.setUint32(b,c%3,true);dv2.setUint32(b+4,(c/3)|0,true);dv2.setUint32(b+13,4096,true);}
    for(let a=0;a<15;a++)for(let r=0;r<24;r++){
     let x=r*2,y=28-a*2,c=(x>>4)+3*(y>>4),b=8+h2.length+c*(17+4*4096);
     dv2.setUint32(b+17+4*((x%16)+16*(y%16)),1+(a<<12)+(r<<20),true);
    }
    load(buf2,0,0);
    yaw=0;pitch=0;distance=3.99;target=[0,1.45,0];
} else {
    load(Uint8Array.from(atob('INSERT'),c=>c.charCodeAt(0)).buffer,0,0);
    yaw=.58;pitch=.28;distance=3;
    target=V.sub([1.50,1.62,2.55-5/128],[3*Math.sin(yaw)*Math.cos(pitch),3*Math.sin(pitch),3*Math.cos(yaw)*Math.cos(pitch)]);
}
document.documentElement.style.overflow='hidden';
document.body.style.overflow='hidden';
canvas.style.cssText="position:fixed;inset:0;width:100vw;height:100vh;z-index:9999";
document.body.appendChild(canvas);
requestAnimationFrame(render)
'@
$source = $source.Replace('antialias:true','antialias:false').Replace('drawList(list.filter','drawList(list.slice(1).filter').Replace('gl.clearColor(.60,.72,.75,1)','gl.clearColor(1,0,1,1)')
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing @'
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
public static class Coverage {
    static bool Magenta(byte[] bytes,int i) {
        return bytes[i]==255 && bytes[i+1]==0 && bytes[i+2]==255;
    }
    public static string Compare(string view,string ppm,string png) {
        var raw=File.ReadAllBytes(ppm);
        const int pixels=1920*1080, offset=17;
        if (raw.Length!=offset+3*pixels) throw new Exception("Expected 1080p P6");
        var rgb=new byte[pixels*4];
        using (var image=new Bitmap(png)) {
            var data=image.LockBits(new Rectangle(0,0,1920,1080),ImageLockMode.ReadOnly,PixelFormat.Format32bppArgb);
            Marshal.Copy(data.Scan0,rgb,0,rgb.Length);
            image.UnlockBits(data);
        }
        int native=0, lab=0, overlap=0, far=0, normals=0;
        for (int i=0;i<pixels;i++) {
            int k=offset+3*i;
            bool hit=!Magenta(raw,k), refHit=!Magenta(rgb,4*i);
            if (hit) native++;
            if (refHit) lab++;
            if (hit && refHit) {
                overlap++;
                for(int c=0;c<3;c++)
                    if (Math.Abs(raw[k+c]-rgb[4*i+2-c])>1) { normals++; break; }
            } else if (hit!=refHit) {
                bool boundary=false;
                for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) {
                    int j=i+1920*y+x;
                    if (j>=0 && j<pixels && !Magenta(raw,offset+3*j)==refHit) boundary=true;
                }
                if (!boundary) far++;
            }
        }
        int diff=native+lab-2*overlap;
        if (overlap<100000 || diff>overlap/500 || far>0 || normals>overlap/200)
            throw new Exception(view+" coverage or normals diverged: "+overlap+" / "+diff+" / "+far+" / "+normals);
        return string.Join(",",view,native,lab,overlap,diff,far,normals);
    }
}
'@
'view,native,field_lab,overlap,coverage_diff,away_from_edge,normal_diff'
foreach ($view in 'stove','gallery') {
    $page = Join-Path $binPath ("reference-" + [guid]::NewGuid() + ".html")
    $png = Join-Path $binPath ("reference-" + $view + "-" + [guid]::NewGuid() + ".png")
    $start = $init.Replace('INSERT',$stove).Replace('TEST_GALLERY',($view -eq 'gallery').ToString().ToLowerInvariant())
    try {
        [IO.File]::WriteAllText($page,$source.Replace('if(gl)initGL();switchScene();requestAnimationFrame(render)',$start))
        $url = [uri]::new($page).AbsoluteUri
        $argsLine = "--headless=new --no-first-run --disable-background-networking --disable-extensions --user-data-dir=`"$binPath\field-lab-profile`" --window-size=1920,1080 --force-device-scale-factor=1 --virtual-time-budget=3000 --screenshot=`"$png`" `"$url`""
        $process = Start-Process -FilePath $Edge -ArgumentList $argsLine -PassThru -WindowStyle Hidden
        if (!$process.WaitForExit(60000) -or $process.ExitCode) { throw "Field Lab render failed" }
        [Coverage]::Compare($view,(Join-Path $binPath "asset-grid-$view-mask.ppm"),$png)
    } finally {
        foreach ($item in $page,$png) {
            if (Test-Path -LiteralPath $item) { Remove-Item -LiteralPath $item }
        }
    }
}
