# Called by MakerDesktop.ps1 -Design. Exercise the visible editor and its
# file dialogs. Every assembly starts empty. A saved part can be reused.
function Set-PartField([int]$id,[int]$n) {
    if(![MakerUI]::SetWindowText([MakerUI]::GetDlgItem($h,$id),"$n")){throw 'Part field'}
}
function Show-Stamp($name) {
    Invoke-MakerButton 20
    Save-MakerImage $name
    Invoke-MakerButton 21
}
function Select-SavedPart([string]$name) {
    $file=(Resolve-Path -LiteralPath "$dir/$name.mvx").Path
    [void][MakerUI]::PostMessage([MakerUI]::GetDlgItem($h,61),245,0,0)
    for($i=0;$i -lt 65;$i++) {
        Start-Sleep -Milliseconds 100
        $d=[MakerUI]::GetLastActivePopup($h)
        if($i -gt 3 -and $d -ne $h -and [MakerUI]::SetFileName($d,$file)) {
            [void][MakerUI]::PostMessage($d,273,1,0)
            Start-Sleep -Milliseconds 260
            return
        }
    }
    throw "Could not open $name"
}
foreach($item in $Design.Split(',')) {
    $output=Join-Path $dir "$item.mvx"
    if(Test-Path -LiteralPath $output){throw "Output exists $output"}
    if($item -in 'glazed','half-glaze'){Start-Maker (Resolve-Path "$PSScriptRoot/../game/content/objects/mug-mod.mvx").Path}
    elseif($item -eq 'chair'){Start-Maker (Resolve-Path "$PSScriptRoot/../game/content/objects/seat.mvx").Path}
    elseif($item -eq 'seat'){Start-Maker (Resolve-Path "$PSScriptRoot/../game/content/objects/stool-mod.mvx").Path}
    else{Start-Maker}
    Write-Host "Creating $item"
    if($item -in 'mug','flower','leaf','petal','stem','handle'){Select-MakerProfile 1 24}
    switch($item) {
        handle {
            Select-MakerProfile 16
            Select-MakerMaterial 20
            Set-MakerWall 3
            Set-MakerBrush 9 18 4 0 0 -2
        }
        mug {
            Select-MakerMaterial 20
            Select-MakerProfile 13
            Set-MakerBrush 22 2 22 -11 0 -11
            Select-MakerMaterial 19
            Set-MakerBrush 26 2 26 -13 2 -13
            Select-MakerProfile 14
            Set-MakerWall 2
            Set-MakerBrush 26 16 26 -13 4 -13 -Preview
            Show-Stamp 'tube'
            Select-MakerMaterial 20
            Set-MakerBrush 26 2 26 -13 20 -13
            Select-MakerMaterial 19
            Set-MakerBrush 26 2 26 -13 22 -13
            Select-MakerMaterial 20
            Set-MakerWall 3
            Set-MakerBrush 28 1 28 -14 24 -14
            Select-SavedPart 'handle'
            Set-MakerBrush 1 1 1 13 4 -2 -Preview
            Show-Stamp 'joined-grip'
            Invoke-MakerButton 5
            Invoke-MakerButton 7
        }
        leg {
            Select-MakerMaterial 18
            Set-MakerBrush 5 49 5 0 0 0
        }
        rod {
            Select-MakerMaterial 17
            Select-MakerProfile 13
            Set-MakerBrush 10 36 10 -5 0 -5
        }
        taper {
            Select-MakerMaterial 18
            Select-MakerProfile 18
            Set-MakerWall 6
            Set-MakerBrush 18 30 18 -9 0 -9 -Preview
            Show-Stamp 'taper-preview'
        }
        knob {
            Select-MakerMaterial 10
            Select-MakerProfile 19
            Set-MakerBrush 18 18 18 -9 0 -9
        }
        leaf {
            Select-MakerMaterial 22
            Select-MakerProfile 8
            Set-MakerBrush 16 1 7 0 0 -3
        }
        petal {
            Select-MakerMaterial 23
            Select-MakerProfile 8
            Set-MakerBrush 11 1 5 0 0 -2
        }
        stem {
            Select-MakerMaterial 21
            Select-MakerProfile 9
            Set-MakerWall 2
            Set-MakerBrush 7 39 2 -3 0 0
        }
        arch {
            Select-MakerMaterial 18
            foreach($x in -24,18){Set-MakerBrush 6 24 8 $x 0 -4}
            Select-MakerProfile 15
            Set-MakerWall 6
            Set-MakerBrush 48 24 8 -24 24 -4 -Preview
            Show-Stamp 'voussoir'
            Select-MakerProfile 0
            Select-MakerMaterial 17
            foreach($x in -25,17){
                Set-MakerBrush 8 3 10 $x 0 -5
                Set-MakerBrush 8 2 10 $x 22 -5
            }
            Select-MakerMaterial 10
            Set-MakerBrush 4 5 1 -2 43 4
        }
        sections {
            Select-MakerProfile 13
            Select-MakerMaterial 20
            Set-MakerBrush 2 1 2 0 0 0
            Set-MakerBrush 3 1 3 3 0 0
            Set-MakerBrush 4 1 4 7 0 0
            Invoke-MakerButton 18
            Invoke-MakerButton 6
            Invoke-MakerClick 65 249
            Invoke-MakerClick 200 249
            Save-MakerImage 'compact'
            Invoke-MakerClick 200 249
            Invoke-MakerButton 19
        }
        stool {
            Select-SavedPart 'leg'
            Set-PartField 110 2
            Set-PartField 111 29
            Set-MakerBrush 1 1 1 -17 0 -17 -Preview
            Show-Stamp 'paired-legs'
            Set-MakerBrush 1 1 1 -17 0 12
            Select-MakerProfile 0
            Select-MakerMaterial 17
            foreach($x in -16,13){Set-MakerBrush 3 4 24 $x 11 -12}
            foreach($z in -16,13){Set-MakerBrush 24 4 3 -12 14 $z}
            foreach($x in -17,12){Set-MakerBrush 5 7 24 $x 42 -12}
            foreach($z in -17,12){Set-MakerBrush 24 7 5 -12 42 $z}
            Select-MakerShape 2
            $brace=4
            Select-MakerProfile 6
            Invoke-MakerButton 14
            Invoke-MakerButton 14
            foreach($z in -16,13){Set-MakerBrush $brace $brace 3 -12 (42-$brace) $z}
            Invoke-MakerButton 13
            Invoke-MakerButton 13
            Set-MakerBrush $brace $brace 3 (12-$brace) (42-$brace) 13 -Preview
            Invoke-MakerButton 20
            Save-MakerImage 'stool-frame'
            Invoke-MakerButton 21
            Set-MakerBrush $brace $brace 3 (12-$brace) (42-$brace) -16
            Invoke-MakerButton 15
            Select-MakerShape 0
            Select-MakerProfile 13
            Select-MakerMaterial 18
            Set-MakerBrush 48 2 48 -24 49 -24
            Select-MakerMaterial 17
            Set-MakerBrush 52 4 52 -26 51 -26 -Preview
            Show-Stamp 'seat'
            Select-MakerMaterial 18
            Set-MakerBrush 52 1 52 -26 55 -26
            Select-MakerProfile 17
            Select-MakerMaterial 17
            Set-MakerBrush 48 1 48 -24 56 -24
            Select-MakerProfile 0
            Select-MakerShape 1
            Select-MakerMaterial 11
            foreach($x in -16,13){foreach($z in -16,13){Set-MakerBrush 3 1 3 $x 57 $z}}
        }
        flower {
            Select-MakerProfile 13
            Select-MakerMaterial 20
            Set-MakerBrush 11 2 11 -5 0 -5
            Select-MakerMaterial 19
            Set-MakerBrush 13 6 13 -6 2 -6
            Select-MakerMaterial 20
            Select-MakerProfile 14
            Set-MakerBrush 15 3 15 -7 8 -7
            Select-MakerProfile 13
            Select-MakerMaterial 18
            Set-MakerBrush 11 3 11 -5 8 -5
            Select-SavedPart 'stem'
            Set-MakerBrush 1 1 1 -3 11 0
            Select-SavedPart 'leaf'
            Set-MakerBrush 1 1 1 -1 20 -3
            Invoke-MakerButton 62
            Set-MakerBrush 1 1 1 -15 34 -3 -Preview
            Show-Stamp 'mirror-leaf'
            Select-MakerProfile 13
            Select-MakerMaterial 21
            Set-MakerBrush 7 1 7 -3 50 -3
            Select-SavedPart 'petal'
            Set-MakerBrush 1 1 1 2 51 -2
            Invoke-MakerButton 62
            Set-MakerBrush 1 1 1 -12 51 -2
            Invoke-MakerButton 13
            Set-MakerBrush 1 1 1 -2 51 3
            Invoke-MakerButton 62
            Set-MakerBrush 1 1 1 -2 51 -13
            Invoke-MakerButton 15
            Select-MakerProfile 11
            Select-MakerMaterial 23
            Set-MakerWall 5
            foreach($p in @(@(1,1),@(1,-8),@(-8,-8),@(-8,1))){
                Set-MakerBrush 9 1 9 $p[0] 52 $p[1]
                Invoke-MakerButton 13
            }
            Select-MakerProfile 13
            Select-MakerMaterial 24
            Set-MakerBrush 7 2 7 -3 51 -3
            Select-MakerProfile 17
            Select-MakerMaterial 15
            Set-MakerBrush 5 1 5 -2 53 -2
        }
        default {. (Join-Path $PSScriptRoot 'ShapeMaker.ps1')}
    }
    Invoke-MakerButton 6
    Save-MakerImage "$item-final"
    if($item -in 'mug','stool','rod','knob','arch','taper','flower') {
        if($item -eq 'arch'){Invoke-MakerButton 16}else{Invoke-MakerButton 18}
        Invoke-MakerClick 200 249
        Save-MakerImage "$item-cells"
        Invoke-MakerClick 200 249
    }
    Save-MakerAsset $output
    Close-Maker
    & "$Build/voxel_object.exe" $output --check
    if($LASTEXITCODE){throw "Bad asset"}
    if($CheckExamples) {
        $expected="$PSScriptRoot/../game/content/objects/$item-mod.mvx"
        if(!(Test-Path -LiteralPath $expected)){$expected="$PSScriptRoot/../game/content/objects/$item.mvx"}
        if(!(Test-Path -LiteralPath $expected)){$expected="$PSScriptRoot/../game/content/objects/parts/$item.mvx"}
        if((Get-FileHash -LiteralPath $output).Hash -ne (Get-FileHash -LiteralPath $expected).Hash){
            throw "Saved $item differs from the packaged MVX"
        }
    }
    Start-Maker $output
    Move-MakerView 118 0
    Save-MakerImage "$item-reopened"
    Move-MakerView 0 60
    Save-MakerImage "$item-high"
    Close-Maker
}
