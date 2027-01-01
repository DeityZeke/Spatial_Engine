# Generate shader-only references in an isolated folder. Run from the repository root.
# The two Git revisions are needed only to repeat this historical measurement.
param([string]$Build='build-unified')
$ErrorActionPreference='Stop'
$cache=Join-Path $Build 'CMakeCache.txt'
$glsl=((Select-String -Path $cache -Pattern '^GLSL_VALIDATOR:FILEPATH=').Line -split '=',2)[1]
$dir=(New-Item -ItemType Directory -Path (Join-Path $Build 'cave-controls') -Force).FullName
foreach($variant in 'wq1','wq2','prior','breakdown') {
    $ref=if($variant -eq 'wq1'){'23d0d91'}else{'32c646e'}
    $folder=(New-Item -ItemType Directory -Path (Join-Path $dir $variant) -Force).FullName
    Copy-Item -LiteralPath (Join-Path $Build 'A_Simple_Little_World.exe') -Destination $folder
    git archive --format=zip --output="$folder/source.zip" $ref games/clearing
    if($LASTEXITCODE){throw "Missing source for $ref"}
    Expand-Archive -LiteralPath "$folder/source.zip" -DestinationPath $folder -Force
    $root=Join-Path $folder 'games/clearing'
    $comp=Join-Path $root 'terrain.comp'
    $source=[IO.File]::ReadAllText($comp)
    if($variant -eq 'prior') {
        # WQ3 passes the stencil address in the high bits of the final word.
        # WQ2 tested the whole word to detect the eastern extension.
        $source=$source.Replace('uint populated;', 'uint projection;').Replace('populated','(projection & 3u)')
    }
    if($variant -eq 'breakdown') {
        # Keep the original heading to select the stage, then aim all four rays along +X.
        $source=$source.Replace('int highBase()',@'
int stage() { return forward.x>.5?1:forward.z<-.5?2:forward.x<-.5?3:0; }
#define forward vec3(0.995004165, -0.099833417, 0.)
int highBase()
'@).Replace('StrataHit gate=strataTrace(eye,d,1950.);','StrataHit gate=stage()==3?StrataHit(-1.,0,0,vec2(0),vec3(0)):strataTrace(eye,d,1950.);').Replace('distanceM=t;', 'distanceM=t; if(stage()==1)return vec3(t*.02);').Replace('float outside=skyAccess','float outside=stage()==2?.0:skyAccess').Replace('float ao=shadeAround','float ao=stage()==2?.0:shadeAround').Replace('if(direct>0.)direct*=shadow','if(stage()!=2 && direct>0.)direct*=shadow')
    }
    if($variant -in 'prior','breakdown') {
        $comp=Join-Path $folder 'probe.comp'
        [IO.File]::WriteAllText($comp,$source)
    }
    & $glsl "-I$root" -V $comp -o "$folder/terrain.spv"
    if($LASTEXITCODE){throw "Failed to build $variant"}
}

