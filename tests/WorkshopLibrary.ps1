# Exercise a private catalogue far beyond the installed library.
param([string]$Build='build-unified',[int]$Count=10000)
$ErrorActionPreference='Stop'
$dir=New-Item -ItemType Directory -Path (Join-Path $Build ('catalogue-'+[guid]::NewGuid()))
Copy-Item -LiteralPath "$Build/material_scene_tests.exe" -Destination $dir.FullName
Copy-Item -LiteralPath "$Build/objects" -Destination $dir.FullName -Recurse
Push-Location -LiteralPath $dir.FullName
try {
    $path=(Resolve-Path 'objects/materials.txt').Path
    $manifest=[IO.File]::ReadAllText($path).Replace([string][char]13,'')
    if($manifest -notmatch '^MATERIALS1 (\d+)' -or !$manifest.Contains("FOCUS1 ")){throw 'Unexpected stock catalogue'}
    $stock=[int]$Matches[1]
    if($Count -le $stock -or $Count -gt 65535){throw 'Use a larger count within the index range'}
    $source=(Resolve-Path 'objects/parts/handle.mvx').Path
    $rows=[Text.StringBuilder]::new()
    for($i=$stock;$i -lt $Count;$i++){
        $name="grip-$i.mvx"
        [IO.File]::Copy($source,"$($dir.FullName)/objects/$name")
        [void]$rows.Append("$name 1 20 ceramic`n")
    }
    $larger=$manifest.Replace("MATERIALS1 $stock","MATERIALS1 $Count").Replace('FOCUS1 ',"$($rows.ToString())FOCUS1 ")
    [IO.File]::WriteAllText($path,$larger)
    & .\material_scene_tests.exe --catalogue $Count
    if($LASTEXITCODE){throw 'Additional definitions rejected'}
    [IO.File]::WriteAllText($path,$larger.Replace("$name 1 20 ceramic","$name 1 19 ceramic"))
    $ErrorActionPreference="Continue"
    $result=& .\material_scene_tests.exe --catalogue $Count 2>&1
    $ErrorActionPreference="Stop"
    if(!$LASTEXITCODE -or "$result" -notlike "*Unbound slot 20 in $name*"){throw "Unexpected result $result"}
    "Missing binding rejected at $name."
} finally {Pop-Location}
