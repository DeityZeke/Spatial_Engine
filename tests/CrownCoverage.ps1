param([Parameter(Mandatory)][string]$Directory)
$ErrorActionPreference='Stop'
# Fixed centre window excludes most of the ground. Compare presented colour
# with the same camera and woody structure after stripping its foliage.
Add-Type -TypeDefinition @"
using System;
using System.IO;
public static class CrownDelta {
    public static int Count(string path,string bare){
        byte[] a=File.ReadAllBytes(path),b=File.ReadAllBytes(bare);
        const string header="P6\n1920 1080\n255\n";
        foreach(var image in new[]{a,b})
            if(image.Length!=header.Length+1920*1080*3 ||
               System.Text.Encoding.ASCII.GetString(image,0,header.Length)!=header)
                throw new Exception("Expected a 1920 x 1080 P6 capture");
        int n=0;
        for(int y=0;y<800;++y)for(int x=480;x<1440;++x){
            int i=header.Length+3*(x+1920*y);
            if(Math.Abs(a[i]-b[i])+Math.Abs(a[i+1]-b[i+1])+Math.Abs(a[i+2]-b[i+2])>=40)n++;
        }
        return n;
    }
}
"@
foreach($tree in 'oak','pine','birch'){
    foreach($yaw in 0,30,60){
        $base="$Directory/$tree-$yaw"
        $row=[ordered]@{species=$tree;yaw=$yaw}
        foreach($mode in 'production','reference','direct','prepared'){
            $wood=switch($mode){production{'trunk'}reference{'wood'}default{'bare'}}
            $row[$mode]=[CrownDelta]::Count("$base-$mode.ppm","$base-$wood.ppm")
        }
        [pscustomobject]$row
    }
}
