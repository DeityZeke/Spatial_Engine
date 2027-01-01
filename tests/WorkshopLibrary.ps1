# Add a thirty-seventh physical definition in a private test package.
param([string]$Build='build-unified')
$ErrorActionPreference='Stop'
$dir=New-Item -ItemType Directory -Path (Join-Path $Build ('catalogue-'+[guid]::NewGuid()))
Copy-Item -LiteralPath "$Build/material_scene_tests.exe" -Destination $dir.FullName
Copy-Item -LiteralPath "$Build/objects" -Destination $dir.FullName -Recurse
Push-Location -LiteralPath $dir.FullName
try {
    $path=(Resolve-Path 'objects/materials.txt').Path
    $manifest=[IO.File]::ReadAllText($path).Replace([string][char]13,'')
    if(!$manifest.StartsWith("MATERIALS1 36`n") -or !$manifest.Contains("FOCUS1 ")){throw 'Unexpected stock catalogue'}
    Copy-Item -LiteralPath objects/parts/handle.mvx -Destination objects/grip.mvx
    $larger=$manifest.Replace('MATERIALS1 36','MATERIALS1 37').Replace('FOCUS1 ',"grip.mvx 1 20 ceramic`nFOCUS1 ")
    [IO.File]::WriteAllText($path,$larger)
    & .\material_scene_tests.exe
    if($LASTEXITCODE){throw 'Additional component rejected'}
    [IO.File]::WriteAllText($path,$larger.Replace('grip.mvx 1 20 ceramic','grip.mvx 1 19 ceramic'))
    $ErrorActionPreference="Continue"
    $result=& .\material_scene_tests.exe 2>&1
    $ErrorActionPreference="Stop"
    if(!$LASTEXITCODE -or "$result" -notmatch 'Unbound slot 20 in grip.mvx'){throw "Unexpected result $result"}
    'Additional definition accepted with explicit binding. Missing slot rejected.'
} finally {Pop-Location}
