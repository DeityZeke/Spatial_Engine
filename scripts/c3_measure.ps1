# Use an independent working directory and save root for each run.
param([string]$Build='build-unified',[Parameter(Mandatory=$true)][string]$Output,
      [switch]$Observers)
$ErrorActionPreference='Stop'
$bin=(Resolve-Path -LiteralPath $Build).Path
if(Test-Path -LiteralPath $Output){throw 'Choose a new output directory'}
$folder=New-Item -ItemType Directory -Path $Output
$oldRoot=$env:SPATIAL_SAVE_DIR
$oldGame=$env:ASLW_SAVE_DIR
function Invoke-SessionStudy([string]$name,[string]$program,[string[]]$options) {
    $path=Join-Path $bin ($program+'_bench.exe')
    & $path @options | Set-Content -Encoding ascii "$folder\$name.csv"
    if($LASTEXITCODE){throw "$program failed ($LASTEXITCODE)"}
    "$name complete"
}
Push-Location -LiteralPath $folder
try {
    $env:ASLW_SAVE_DIR=$env:SPATIAL_SAVE_DIR="$folder\saves"
    Invoke-SessionStudy timber timber_session @('timber.dat')
    Invoke-SessionStudy regional regional_session
    Invoke-SessionStudy burst8 region_burst @('8')
    Invoke-SessionStudy burst16 region_burst @('16')
    Invoke-SessionStudy soak session_soak @('--quick')
    if($Observers){Invoke-SessionStudy observers shared_observer}
} finally {
    $env:SPATIAL_SAVE_DIR=$oldRoot
    $env:ASLW_SAVE_DIR=$oldGame
    Pop-Location
}
