# Offline preservation check. This is deliberately independent of build and test discovery.
param([switch]$Full)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$dir=Join-Path $root 'snapshots/experimental_12_31_26'
$manifest=Join-Path $PSScriptRoot 'experimental_12_31_26.sha256'
if((Get-FileHash -LiteralPath $manifest).Hash -ne (Get-FileHash -LiteralPath "$dir/SHA256SUMS").Hash){
    throw 'Snapshot checksum manifest changed'
}
$items=Get-Content -LiteralPath $manifest
foreach($line in $items){
    if($line -cnotmatch '^([A-F0-9]{64})  ([a-zA-Z0-9_.-]+)$'){throw "Invalid manifest entry $line"}
    $hash=$Matches[1]
    $name=$Matches[2]
    $file=Get-Item -LiteralPath (Join-Path $dir $name)
    if(!$file.IsReadOnly){throw "$name is writable"}
    if(!$Full -and $file.Extension -eq '.tar'){continue}
    if((Get-FileHash -LiteralPath $file.FullName).Hash -ne $hash){throw "$name changed"}
    "Verified $name"
}
# This separate archive was created during cleanup. It does not alter the
# signed-off contents of the original read-only directory.
$extra=Join-Path $root 'snapshots/experimental_12_31_26_supplement.zip'
if(Test-Path -LiteralPath $extra){
    $item=Get-Item -LiteralPath $extra
    if(!$item.IsReadOnly -or (Get-FileHash -LiteralPath $extra).Hash -ne 'DA5DBA1247FFF8442B67322BD4AD35798B2CE129D5C308A92843CC65F448945E'){
        throw 'The supplemental recovery archive changed'
    }
    'Verified experimental_12_31_26_supplement.zip'
}else{
    'The separate cleanup supplement is absent. Its digest is in docs/Pre_C3.md.'
}
if(!$Full){'Use -Full to rehash the two local evidence archives too.'}
