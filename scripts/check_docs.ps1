# Validate repository-local links and the distinct acceptance and preservation records.
# Run from any working directory. No build tree or network required.
param([switch]$UpdateMatrix)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
. (Join-Path $PSScriptRoot 'capability_matrix.ps1')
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
# Reviewed catalogue at 0bc24fe. A deliberate criterion revision must update
# this digest in the same review. Normalize line endings, retain row order.
$criteria=($pages['docs/Verification_and_Benchmarking.md'].Split([char]10) |
    Where-Object {$_ -cmatch '^\| [FS]-\d\d '} | ForEach-Object {$_.TrimEnd([char]13)}) -join [char]10
$hasher=[Security.Cryptography.SHA256]::Create()
try {
    $hash=[BitConverter]::ToString($hasher.ComputeHash([Text.Encoding]::UTF8.GetBytes($criteria))).Replace('-','')
} finally { $hasher.Dispose() }
if($hash -ne '5BD80C1AF18E158D8306A892F6B8CAEA86666CA6ED2A0E5347FBC4A69056CA21'){
    $errors.Add('Formal acceptance criteria differ from the reviewed catalogue')
}
foreach($id in $status.Keys){
    $fields=$status[$id].Split('|').Trim()
    if($fields[3] -cnotin 'Planned','Explored','Demonstrated','Integrated','Verified' -or
       ($fields[3] -eq 'Verified' -and $fields[4] -notmatch '\]\(')){
        $errors.Add("Invalid acceptance status or missing evidence for $id")
    }
}
$beforeInventory=$errors.Count
$inventory=Get-RegisterRows 'docs/Capability_Inventory.md' '([A-Z]+-\d{2,})'
# Every recorded capability and criterion has exactly one primary campaign.
$assigned=@{}
foreach($line in $pages['docs/todo/Outstanding_Work.md'].Split([char]10)){
    if($line -notmatch '^\| [0-9]{2}[^|]*\| ([^|]+)\|'){continue}
    foreach($entry in $Matches[1].Trim().Split(',').Trim()){
        if($entry -cnotmatch '^([A-Z]+)-(\d{2})(?:\u2013(\d{2}))?$'){
            $errors.Add("Invalid campaign range $entry")
            continue
        }
        $family=$Matches[1]
        $first=[int]$Matches[2]
        $last=if($Matches[3]){[int]$Matches[3]}else{$first}
        if($last -lt $first){$errors.Add("Reversed campaign range $entry")}
        for($index=$first;$index -le $last;$index++){
            $id='{0}-{1:00}' -f $family,$index
            if($assigned[$id] -or !($inventory[$id] -or $status[$id])){$errors.Add("Duplicate or unknown campaign entry $id")}
            $assigned[$id]=$true
        }
    }
}
foreach($id in @($inventory.Keys)+@($status.Keys)){
    if(!$assigned[$id]){$errors.Add("Missing campaign for $id")}
}
# Preservation IDs are append-only. Additional families and later IDs are allowed.
$baseline=@{SP=14;GEO=12;MAT=10;HEAT=9;FIRE=9;AIR=20;STEP=11;WATER=28
            RIG=10;DRIVE=15;HYD=6;TIME=2;VIEW=17;SND=4;RUN=9;LAND=22}
foreach($family in $baseline.Keys) {
    foreach($i in 1..$baseline[$family]){
        $id='{0}-{1:00}' -f $family,$i
        if(!$inventory[$id]){$errors.Add("Missing preservation row $id")}
    }
}
$blank=[string][char]0x2014
$resultLink='\]\(\.\./benchmarks/results/[^)]+\)'
$sourceLink='\]\(\.\./(engine|game|client|server|network|apps|games|examples|benchmarks)/[^)]+\)'
$testLink='\]\(\.\./(tests|client|game|games|benchmarks)/[^)]+\)'
foreach($id in $inventory.Keys) {
    $v=$inventory[$id].Split('|').Trim()
    if($v.Length -ne 16 -or $v[11] -cnotin 'Pending','Implemented','Verified' -or
       $v[12] -cnotin 'Ready','Trial','Planned','Deferred' -or
       $v[13] -cnotin 'Open','Partial','Verified' -or
       $v[9] -cnotin 'Preserve','Merge','Reference only','Replace','Defer' -or
       !$v[3] -or !$v[8] -or !$v[10]){
        $errors.Add("Invalid inventory row $id")
        continue
    }
    if($v[12] -in 'Ready','Trial'){
        if($v[4] -notmatch $sourceLink){$errors.Add("Missing implementation for $id")}
    }elseif($v[11] -ne 'Pending' -or $v[13] -ne 'Open'){
        $errors.Add("Unimplemented capability claims verification or world use for $id")
    }
    if($v[13] -ne 'Open' -and $v[5] -notmatch $testLink){$errors.Add("Missing local check for $id")}
    if($v[6] -ne $blank -and $v[6] -notmatch $resultLink){$errors.Add("Missing benchmark result for $id")}
    if(($v[11] -eq 'Pending' -and $v[14] -ne $blank) -or
       ($v[11] -ne 'Pending' -and $v[14] -notmatch $resultLink)){
        $errors.Add("World status lacks matching evidence for $id")
    }
    $proof=[regex]::Match($v[14],'\[world check\]\((\.\./benchmarks/results/[^)]+)\)')
    if(($v[11] -eq 'Verified') -ne $proof.Success -or ($proof.Success -and
       ($v[13] -ne 'Verified' -or $v[14] -notmatch "$resultLink.*\[world check\]" -or
       $v[5].Contains($proof.Groups[1].Value) -or
       $v[14].Substring(0,$proof.Index).Contains('('+$proof.Groups[1].Value+')')))){
        $errors.Add("Integrated verification needs a distinct result for $id")
    }
}
$matrixPath='docs/Capability_Progress.md'
if($inventory.Count -and $errors.Count -eq $beforeInventory){
    $expected=New-CapabilityMatrix $pages['docs/Capability_Inventory.md'] $pages['docs/C3_Migration.md']
    $actual=[string]$pages[$matrixPath]
    if($actual.Replace("`r`n","`n") -cne $expected){
        if($UpdateMatrix){
            [IO.File]::WriteAllText((Join-Path $root $matrixPath),$expected,[Text.UTF8Encoding]::new($false))
            & $PSCommandPath
            return
        }
        $errors.Add("Stale $matrixPath. Run check_docs.ps1 -UpdateMatrix")
    }
}
$progress=$pages['docs/Progress_Tracker.md']
$tracked=@{}
foreach($line in $progress.Split([char]10)) {
    if($line -notmatch '^\| ' -or $line.StartsWith('| Capability')){continue}
    $fields=$line.Split('|')
    $state=$fields[2].Trim()
    $checked=$fields[3].Trim() -eq [string][char]0x2713
    $live=$fields[4].Trim() -in 'Live','Replay'
    if($fields.Length -ne 7 -or $state -notin 'Ready','Trial','Planned','Deferred' -or
       $fields[3].Trim() -notin ([string][char]0x2713),([string][char]0x2014) -or
       $fields[4].Trim() -notin 'Pending','Live','Replay' -or ($checked -ne ($line -match '\[checks\]\(')) -or
       (($live -or $checked) -and $state -in 'Planned','Deferred')){$errors.Add("Inconsistent tracker row $line")}
    $hasWorldEvidence=$false
    foreach($m in [regex]::Matches($line,'\b[A-Z]+-\d{2,}\b')){
        $id=$m.Value
        if(!$inventory[$id] -and !$status[$id]){$errors.Add("Unknown tracker ID $id")}
        if(!$inventory[$id]){continue}
        $v=$inventory[$id].Split('|').Trim()
        if($v[11] -in 'Implemented','Verified'){$hasWorldEvidence=$true;$tracked[$id]=$true}
        if($v[14].StartsWith('[replay](') -ne ($fields[4].Trim() -eq 'Replay')){
            $errors.Add("World workload disagrees with inventory for $id")
        }
        if($v[12] -cne $state -or ($v[13] -eq 'Verified') -ne $checked){
            $errors.Add("Summary disagrees with inventory for $id")
        }
    }
    if($live -ne $hasWorldEvidence){$errors.Add("World status disagrees with inventory $line")}
}
foreach($id in $inventory.Keys) {
    if($inventory[$id].Split('|')[11].Trim() -in 'Implemented','Verified' -and !$tracked[$id]){
        $errors.Add("Missing shared-world tracker entry for $id")
    }
}
if(!$inventory.Count -or !$progress){throw 'Missing preservation or progress register'}
$researchPath='docs/research/Comparative_Research_Register.md'
$research=Get-RegisterRows $researchPath '([A-Z]+-\d{2,})'
$questions=@{CP=9;SL=10;LI=6;GR=15;IN=19;RW=61}
foreach($family in $questions.Keys){
    foreach($i in 1..$questions[$family]){
        $id='{0}-{1:00}' -f $family,$i
        if(!$research[$id]){$errors.Add("Missing experiment $id")}
    }
}
foreach($id in $research.Keys){
    $v=$research[$id].Split('|').Trim()
    if($v.Length -ne 10 -or $v[2] -notmatch '\]\(' -or $v[3] -cnotin 'Lead','Read' -or
       $v[4] -cnotin 'Yes','No' -or $v[5] -cnotin 'Yes','No' -or
       $v[6] -cnotin 'Yes','Part','No' -or
       $v[7] -cnotin 'Selected','Trial','Rejected','Deferred','Blocked' -or !$v[8]){
        $errors.Add("Invalid experiment record $id")
        continue
    }
    if($v[4] -eq 'Yes'){
        if($v[8] -notmatch '\]\(\.\./\.\./(engine|game|client|server|network|apps|games|benchmarks|examples)/(?!results/)[^)]+\)'){
            $errors.Add("Missing experiment implementation for $id")
        }
    }elseif($v[5] -ne 'No' -or $v[6] -ne 'No' -or $v[7] -in 'Selected','Trial','Rejected'){
        $errors.Add("No local implementation for claimed experiment outcome $id")
    }
    if($v[5] -eq 'Yes' -and $v[8] -notmatch '\]\(\.\./\.\./benchmarks/results/[^)]+\)'){
        $errors.Add("Missing experiment measurement for $id")
    }
    if($v[6] -eq 'Yes' -and $v[8] -notmatch '\]\(\.\./\.\./(tests/|(?:client|game|games)/[^)]+_check\.|benchmarks/[^/]+\.cpp)'){
        $errors.Add("Missing experiment check for $id")
    }
    if($v[7] -eq 'Selected' -and ($v[3] -ne 'Read' -or $v[5] -ne 'Yes' -or $v[6] -ne 'Yes')){
        $errors.Add("Selection without source, measurement and check for $id")
    }
}
& (Join-Path $PSScriptRoot 'check_formations.ps1')
if($errors.Count){$errors;throw "$($errors.Count) documentation errors"}
"Checked $($pages.Count) Markdown files, $count local links, $($status.Count) acceptance IDs, $($inventory.Count) preservation IDs and $($research.Count) experiments."
