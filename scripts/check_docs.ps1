# Validate repository-local links and the distinct acceptance and preservation records.
# Run from any working directory. No build tree or network required.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$paths=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
$files=git -C $root -c core.quotepath=false ls-files --cached --others --exclude-standard
if ($LASTEXITCODE) {throw 'Cannot enumerate repository files'}
$pages=@{}
$anchors=@{}
$errors=[Collections.Generic.List[string]]::new()
foreach($f in $files) {
    $path=Join-Path $root $f
    if(!(Test-Path -LiteralPath $path -PathType Leaf)){continue}
    [void]$paths.Add($f)
    if($f -notmatch '\.md$'){continue}
    $pages[$f]=[regex]::Replace([IO.File]::ReadAllText($path),'(?ms)^\x60{3}.*?^\x60{3}[^\n]*','')
    $a=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach($m in [regex]::Matches($pages[$f],'(?m)^#{1,6} (.+)$')) {
        $slug=($m.Groups[1].Value.Trim().ToLowerInvariant() -replace '[^\p{L}\p{N}\s_-]','') -replace ' ','-'
        $name=$slug
        for($i=1;!$a.Add($name);$i++){$name="$slug-$i"}
    }
    $anchors[$f]=$a
}
$count=0
foreach($f in $pages.Keys) {
    $base=Split-Path (Join-Path $root $f)
    foreach($m in [regex]::Matches($pages[$f],'\[[^\]\n]*\]\(([^)]+)\)')) {
        $ref=$m.Groups[1].Value
        if($ref -match '^(https?://|mailto:)'){continue}
        $count++
        $parts=$ref.Split('#',2)
        $target=$f
        if($parts[0]) {
            $full=[IO.Path]::GetFullPath((Join-Path $base ([Uri]::UnescapeDataString($parts[0]))))
            if(!$full.StartsWith($root+[IO.Path]::DirectorySeparatorChar)){$errors.Add("$f -> $ref");continue}
            $target=$full.Substring($root.Length+1).Replace('\','/')
        }
        if(!$paths.Contains($target) -or ($parts.Length -gt 1 -and $target -match '\.md$' -and
            !$anchors[$target].Contains([Uri]::UnescapeDataString($parts[1])))){$errors.Add("$f -> $ref")}
    }
}
function Get-RegisterRows($file,$pattern) {
    $result=@{}
    foreach($m in [regex]::Matches($pages[$file],"(?m)^\| $pattern .+$")) {
        $id=$m.Groups[1].Value
        if($result.ContainsKey($id)){$errors.Add("Duplicate $id in $file")}
        $result[$id]=$m.Value
    }
    return $result
}
$catalog=Get-RegisterRows 'docs/Verification_and_Benchmarking.md' '([FS]-\d\d)'
$status=Get-RegisterRows 'docs/Implementation_Status.md' '\[([FS]-\d\d)\]\([^)]*\)'
foreach($prefix in 'F','S') {
    $n=if($prefix -eq 'F'){38}else{26}
    foreach($i in 1..$n) {
        $id='{0}-{1:00}' -f $prefix,$i
        if(!$catalog[$id] -or !$status[$id]){$errors.Add("Missing acceptance row $id")}
    }
}
if($catalog.Count -ne 64 -or $status.Count -ne 64){$errors.Add('Check catalogue and status counts')}
$inventory=Get-RegisterRows 'docs/Capability_Inventory.md' '([A-Z]+-\d{2,})'
# Preservation IDs are append-only. Additional families and later IDs are allowed.
$baseline=@{SP=9;GEO=10;MAT=8;HEAT=9;FIRE=9;AIR=19;STEP=11;WATER=16
            RIG=10;DRIVE=15;HYD=6;TIME=2;VIEW=10;SND=4;RUN=9;LAND=4}
foreach($family in $baseline.Keys) {
    foreach($i in 1..$baseline[$family]){
        $id='{0}-{1:00}' -f $family,$i
        if(!$inventory[$id]){$errors.Add("Missing preservation row $id")}
    }
}
foreach($id in $inventory.Keys) {
    $fields=$inventory[$id].Split('|')
    if($fields.Length -ne 13 -or $fields[11].Trim() -notin 'Pending','Implemented','Verified'){$errors.Add("Invalid inventory row $id")}
}
$progress=$pages['docs/Progress_Tracker.md']
$tracked=@{}
foreach($line in $progress.Split([char]10)) {
    if($line -notmatch '^\| ' -or $line.StartsWith('| Capability')){continue}
    $fields=$line.Split('|')
    $state=$fields[2].Trim()
    $checked=$fields[3].Trim() -eq [string][char]0x2713
    $live=$fields[4].Trim() -eq 'Live'
    if($fields.Length -ne 7 -or $state -notin 'Ready','Trial','Planned','Deferred' -or
       $fields[3].Trim() -notin ([string][char]0x2713),([string][char]0x2014) -or
       $fields[4].Trim() -notin 'Pending','Live' -or ($checked -ne ($line -match '\[checks\]\(')) -or
       (($live -or $checked) -and $state -in 'Planned','Deferred')){$errors.Add("Inconsistent tracker row $line")}
    $hasWorldEvidence=$false
    foreach($m in [regex]::Matches($line,'\b[A-Z]+-\d{2,}\b')){
        $id=$m.Value
        if(!$inventory[$id] -and !$status[$id]){$errors.Add("Unknown tracker ID $id")}
        if($inventory[$id] -match '\| (Implemented|Verified) \|'){$hasWorldEvidence=$true;$tracked[$id]=$true}
    }
    if($live -ne $hasWorldEvidence){$errors.Add("World status disagrees with inventory $line")}
}
foreach($id in $inventory.Keys) {
    if($inventory[$id] -match '\| (Implemented|Verified) \|' -and !$tracked[$id]){
        $errors.Add("Missing shared-world tracker entry for $id")
    }
}
if(!$inventory.Count -or !$progress){throw 'Missing preservation or progress register'}
if($errors.Count){$errors;throw "$($errors.Count) documentation errors"}
"Checked $($pages.Count) Markdown files, $count local links, $($status.Count) acceptance IDs and $($inventory.Count) preservation IDs."
