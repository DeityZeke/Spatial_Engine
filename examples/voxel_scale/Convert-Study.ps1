# Convert the offline renderer's RGB output to the gallery's PNG files on Windows.
param([Parameter(Mandatory)][string]$InputDirectory)
$ErrorActionPreference = 'Stop'
$d = (Resolve-Path -LiteralPath $InputDirectory).Path
$out = Join-Path $PSScriptRoot 'images'
New-Item -ItemType Directory -Path $out -Force | Out-Null
Add-Type -AssemblyName PresentationCore
Get-ChildItem -LiteralPath $d -Filter '*.ppm' |
    Where-Object { $_.Name -match '^(yard|bucket|lantern)-(2|4|8|16)\.ppm$' } | ForEach-Object {
    $data=[IO.File]::ReadAllBytes($_.FullName)
    if([Text.Encoding]::ASCII.GetString($data,0,24) -notmatch '^P6\n(\d+) (\d+)\n255\n'){throw 'Bad PPM header'}
    $start=$Matches[0].Length
    $width=[int]$Matches[1]
    $height=[int]$Matches[2]
    if($data.Length -ne $start+$width*$height*3){throw 'Unexpected PPM length'}
    $raw=[byte[]]::new($width*$height*3)
    [array]::Copy($data,$start,$raw,0,$raw.Length)
    $source=[Windows.Media.Imaging.BitmapSource]::Create($width,$height,96,96,[Windows.Media.PixelFormats]::Rgb24,$null,$raw,$width*3)
    $encoder=[Windows.Media.Imaging.PngBitmapEncoder]::new()
    $encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($source))
    $stream=[IO.File]::Create((Join-Path $out ($_.BaseName+'.png')))
    try { $encoder.Save($stream) } finally { $stream.Dispose() }
}
