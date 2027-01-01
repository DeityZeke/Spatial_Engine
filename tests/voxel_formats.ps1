# Optional integration test. These fixtures are generated locally by Blender.
param(
    [string]$BuildDir = 'build-hmesh',
    [string]$Blender = $env:SPATIAL_BLENDER
)
$ErrorActionPreference = 'Stop'
$tool = Join-Path $BuildDir 'voxel_object.exe'
if (!(Test-Path -LiteralPath $tool)) { throw 'Build voxel_object first.' }
if (!$Blender) { $Blender = (Get-Command blender.exe -ErrorAction Stop).Source }
$root = Join-Path $BuildDir ('import witness ' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $root | Out-Null
$previous = $env:SPATIAL_BLENDER
function Get-VoxelOccupancy([string]$Path) {
    # Independently expand the ordered chunk stream and retain signed
    # chunk coordinates while treating every occupied material as one.
    $inputStream = [IO.BinaryReader]::new([IO.File]::OpenRead($Path))
    $mask = [IO.MemoryStream]::new()
    $digest = [Security.Cryptography.SHA256]::Create()
    try {
        if ($inputStream.ReadUInt32() -ne 0x3158564d) { throw 'Bad MVX signature.' }
        $json = $inputStream.ReadBytes($inputStream.ReadInt32())
        $metadata = [Text.Encoding]::UTF8.GetString($json) | ConvertFrom-Json
        for ($i = 0; $i -lt $metadata.chunkCount; ++$i) {
            $mask.Write($inputStream.ReadBytes(12), 0, 12)
            $mode = $inputStream.ReadByte()
            $runs = $inputStream.ReadInt32()
            $length = 0
            for ($j = 0; $j -lt $runs; ++$j) {
                $n = if ($mode -eq 1) { $inputStream.ReadUInt16() } else { 1 }
                $value = [byte]($inputStream.ReadUInt32() -ne 0)
                for ($k = 0; $k -lt $n; ++$k) { $mask.WriteByte($value) }
                $length += $n
            }
            if ($length -ne 4096) { throw 'Bad MVX chunk length.' }
        }
        $mask.Position = 0
        return [BitConverter]::ToString($digest.ComputeHash($mask)).Replace('-', '').ToLowerInvariant()
    } finally {
        $digest.Dispose()
        $inputStream.Dispose()
        $mask.Dispose()
    }
}
try {
    $env:SPATIAL_BLENDER = $Blender
    & $Blender --background --factory-startup --disable-autoexec --offline-mode --python-exit-code 1 --python (Join-Path $PSScriptRoot 'voxel_fixture.py') -- $root | Out-Host
    if ($LASTEXITCODE) { throw 'Could not create test scenes.' }
    foreach ($extension in 'obj','fbx','blend','glb','gltf','ply','stl') {
        $inputFile = Join-Path $root "wheel.$extension"
        $outputFile = Join-Path $root "from-$extension.mvx"
        $summary = & $tool $inputFile $outputFile --cells 96 --solid
        if ($LASTEXITCODE) { throw "Failed $extension import." }
        $reopened = & $tool $outputFile --check
        if ($LASTEXITCODE -or $summary -ne $reopened -or $summary -notmatch '(\d+) occupied cells, (\d+) chunks') {
            throw "Could not reopen $extension."
        }
        $cells = [int]$Matches[1]
        $chunks = [int]$Matches[2]
        if ($cells -lt 37000 -or $cells -gt 40000 -or $chunks -lt 32) { throw "Unexpected $extension coverage." }
        $mask = Get-VoxelOccupancy $outputFile
        if ($extension -eq 'obj') { $reference = $mask }
        if ($reference -ne $mask) { throw "Unexpected $extension occupied cells." }
        [pscustomobject]@{
            format = $extension
            cells = $cells
            chunks = $chunks
            mvxBytes = (Get-Item -LiteralPath $outputFile).Length
            occupiedSHA256 = $mask
            sha256 = (Get-FileHash -LiteralPath $outputFile).Hash.ToLowerInvariant()
        }
    }
} finally {
    $env:SPATIAL_BLENDER = $previous
}
