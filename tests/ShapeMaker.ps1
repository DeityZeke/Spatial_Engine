# A visible desktop sequence for G1b. All geometry is created through
# the editor. The only source copies are the approved G1a mug and stool.
function Invoke-MakerShapeOperation($op,$depth,$corner,$plane,$size,$origin,$preview=''){
    Select-MakerProfile $op 70
    Select-MakerProfile $plane 71
    Select-MakerProfile $corner 72
    Set-PartField 114 $depth
    Set-MakerBrush @size @origin -Preview
    if($preview){Show-Stamp $preview}else{Invoke-MakerButton 21}
}
function Set-MakerSection($d,$thickness,$k,$slope,$corner=0) {
    Select-MakerMaterial 17
    Set-MakerBrush $d $thickness $d 0 0 0
    Invoke-MakerButton 18
    $box=@($d,$thickness,$d)
    if($k){Invoke-MakerShapeOperation 1 $k $corner 0 $box @(0,0,0) "$item-cut"}
    if($slope){Invoke-MakerShapeOperation 2 $slope 0 0 $box @(0,0,0) "$item-refine"}
}
switch($item) {
    blank {Set-MakerSection 24 5 0 0}
    single {Set-MakerSection 24 5 7 0 4}
    octagon {Set-MakerSection 24 5 7 0}
    selected {
        Set-MakerSection 24 5 7 0
        Invoke-MakerShapeOperation 2 9 4 0 @(24,5,24) @(0,0,0) 'one-pair'
    }
    sixteen {
        Set-MakerSection 24 5 7 9
        Invoke-MakerButton 5
        Save-MakerImage 'undo'
        Invoke-MakerButton 7
    }
    {$_ -in 'glazed','half-glaze'} {
        if($item -eq 'glazed'){
            Invoke-MakerButton 73
            Invoke-MakerShapeOperation 7 1 0 0 @(26,20,26) @(-13,4,-13) 'bore'
            Invoke-MakerButton 5
            Invoke-MakerShapeOperation 6 1 4 1 @(18,18,4) @(4,4,-2) 'grip-patch'
            Invoke-MakerButton 5
            Invoke-MakerButton 73
        }
        Invoke-MakerShapeOperation 6 1 0 0 @(26,20,26) @(-13,4,-13) "$item-sand"
        Invoke-MakerButton 73
        Save-MakerImage "$item-mask"
        Invoke-MakerButton 73
        if($item -eq 'half-glaze'){
            Invoke-MakerShapeOperation 8 1 0 0 @(13,20,26) @(0,4,-13) 'restore'
            Invoke-MakerButton 5
            Invoke-MakerButton 7
            Invoke-MakerButton 73
            Save-MakerImage 'half-mask'
            Invoke-MakerButton 73
        }
    }
    seat {
        # Leave the brass pins in place, replace just the mismatched cap.
        Invoke-MakerButton 10
        Set-MakerBrush 52 1 52 -26 56 -26
        Select-MakerProfile 13
        Select-MakerMaterial 17
        Set-MakerBrush 52 1 52 -26 56 -26
        Invoke-MakerShapeOperation 5 1 0 0 @(52,1,52) @(-26,56,-26) 'matched'
    }
    tool-grip {
        Set-MakerSection 16 54 5 6
        Invoke-MakerButton 19
        Invoke-MakerShapeOperation 5 1 0 0 @(16,1,16) @(0,53,0)
        Invoke-MakerShapeOperation 6 1 0 0 @(16,42,16) @(0,6,0) 'sand-handle'
        Select-MakerProfile 14
        Set-MakerWall 2
        Select-MakerMaterial 10
        Set-MakerBrush 20 4 20 -2 1 -2
        Set-MakerBrush 20 4 20 -2 49 -2
    }
    stone {
        Select-MakerMaterial 6
        Set-MakerBrush 32 20 32 0 0 0
        Invoke-MakerShapeOperation 1 9 1 0 @(32,20,32) @(0,0,0)
        Invoke-MakerShapeOperation 2 12 1 0 @(32,20,32) @(0,0,0)
        Invoke-MakerShapeOperation 1 6 2 0 @(32,20,32) @(0,0,0)
        Invoke-MakerShapeOperation 1 13 3 0 @(32,20,32) @(0,0,0)
        Invoke-MakerShapeOperation 1 7 4 0 @(32,20,32) @(0,0,0)
        Invoke-MakerShapeOperation 1 9 4 2 @(32,20,32) @(0,0,0) 'fracture'
        Invoke-MakerShapeOperation 6 1 1 0 @(32,20,32) @(0,0,0)
        Invoke-MakerButton 73
        Save-MakerImage 'weathered'
        Invoke-MakerButton 73
    }
    {$_ -in 's-stem','blade','cup','flat-petal'} {
        Select-MakerProfile 1 24
        if($item -eq 's-stem'){
            Select-MakerMaterial 21
            Select-MakerProfile 20
            Set-MakerBrush 8 40 2 0 0 0
        }elseif($item -eq 'blade'){
            Select-MakerMaterial 22
            Select-MakerProfile 22
            Set-MakerBrush 18 2 8 0 0 0
        }else{
            Select-MakerMaterial 23
            Select-MakerProfile 21
            if($item -eq 'cup'){Set-MakerBrush 13 2 6 0 0 0}
            else{Set-MakerBrush 13 1 6 0 0 0}
        }
    }
    blossom {
        Select-MakerProfile 1 24
        Select-MakerMaterial 20
        Select-MakerProfile 13
        Set-MakerBrush 12 2 12 -6 0 -6
        Select-MakerMaterial 19
        Set-MakerBrush 14 6 14 -7 2 -7
        Select-MakerMaterial 20
        Select-MakerProfile 14
        Set-MakerWall 2
        Set-MakerBrush 16 3 16 -8 8 -8
        Select-MakerProfile 13
        Select-MakerMaterial 18
        Set-MakerBrush 12 3 12 -6 8 -6
        Select-SavedPart 's-stem'
        Set-MakerBrush 1 1 1 -4 11 -1
        Select-MakerProfile 0
        Select-MakerMaterial 21
        Set-MakerBrush 3 1 1 1 23 1
        Set-MakerBrush 3 1 1 -4 39 1
        Select-SavedPart 'blade'
        Set-MakerBrush 1 1 1 4 23 -4
        Invoke-MakerButton 62
        Set-MakerBrush 1 1 1 -22 39 -4
        Select-MakerProfile 13
        Select-MakerMaterial 21
        Set-MakerBrush 10 1 10 -5 51 -5
        Save-MakerImage 'branch'
        Select-SavedPart 'cup'
        Set-MakerBrush 1 1 1 3 52 -3
        Invoke-MakerButton 62
        Set-MakerBrush 1 1 1 -16 52 -3
        Invoke-MakerButton 13
        Set-MakerBrush 1 1 1 -3 52 3
        Invoke-MakerButton 62
        Set-MakerBrush 1 1 1 -3 52 -16 -Preview
        Show-Stamp 'four-petals'
        Invoke-MakerButton 15
        Select-MakerProfile 13
        Select-MakerMaterial 15
        Set-MakerBrush 6 2 6 -3 52 -3
        Select-MakerMaterial 24
        Select-MakerProfile 17
        Set-MakerBrush 6 1 6 -3 54 -3
        Invoke-MakerButton 6
        Invoke-MakerButton 18
        Save-MakerImage 'bloom-top'
        Invoke-MakerButton 16
        Save-MakerImage 'bloom-side'
        Invoke-MakerButton 19
    }
    bowl {
        Select-MakerProfile 13
        Select-MakerMaterial 20
        Set-MakerBrush 16 2 16 -8 0 -8
        Select-MakerMaterial 19
        Set-MakerBrush 20 1 20 -10 2 -10
        Select-MakerProfile 14
        Set-MakerWall 3
        Set-MakerBrush 22 2 22 -11 3 -11
        Set-MakerBrush 24 2 24 -12 5 -12
        Select-MakerMaterial 20
        Set-MakerBrush 26 1 26 -13 7 -13
    }
    trestle {
        Select-MakerMaterial 18
        foreach($x in -34,26){foreach($z in -40,32){
            Set-MakerBrush 8 84 8 $x 0 $z
            Select-MakerMaterial 17
            Set-MakerBrush 10 4 10 ($x-1) 0 ($z-1)
            Select-MakerMaterial 18
        }}
        foreach($x in -33,27){
            Set-MakerBrush 6 10 64 $x 74 -32
            Set-MakerBrush 6 6 64 $x 16 -32
        }
        foreach($z in -39,33){Set-MakerBrush 52 10 6 -26 74 $z}
        Select-MakerMaterial 17
        Set-MakerBrush 54 6 6 -27 16 -3
        Set-MakerBrush 80 5 92 -40 84 -46
        Invoke-MakerShapeOperation 1 5 0 0 @(80,5,92) @(-40,84,-46)
        Select-MakerProfile 0
        Select-MakerMaterial 18
        foreach($z in -23,0,23){Set-MakerBrush 80 1 1 -40 89 $z}
        Select-MakerMaterial 17
        Set-MakerBrush 80 1 92 -40 89 -46
        Invoke-MakerShapeOperation 1 5 0 0 @(80,1,92) @(-40,89,-46)
        Select-MakerMaterial 11
        Select-MakerShape 1
        foreach($x in -32,28){foreach($z in -38,34){Set-MakerBrush 4 1 4 $x 90 $z}}
    }
    terrace {
        Select-SavedPart 'trestle'
        Set-MakerBrush 1 1 1 -40 0 -46
        Select-SavedPart 'seat'
        Set-PartField 110 2
        Set-PartField 113 148
        Set-MakerBrush 1 1 1 -26 0 -100 -Preview
        Show-Stamp 'seating'
        Select-SavedPart 'bowl'
        Set-PartField 110 2
        Set-PartField 111 22
        Set-PartField 113 46
        Set-MakerBrush 1 1 1 -24 90 -36
        Select-MakerProfile 13
        Select-MakerMaterial 18
        Set-MakerBrush 16 2 16 -8 90 -8
        Select-MakerMaterial 19
        Set-MakerBrush 10 16 10 -5 92 -5
        Select-MakerMaterial 16
        Set-MakerBrush 4 5 4 -2 108 -2
        Select-MakerProfile 18
        Set-MakerWall 2
        Select-MakerMaterial 24
        Set-MakerBrush 6 7 6 -3 110 -3
    }
    landing {
        # Two routes to the same quarter-metre threshold. The high X end
        # meets the deck. Keep a 108-cell opening between the jambs.
        Select-MakerMaterial 18
        foreach($z in -120,-4,112){
            Set-MakerBrush 64 26 8 -64 0 $z
            Set-MakerBrush 10 126 8 -64 0 $z
        }
        foreach($x in -52,-26){Set-MakerBrush 6 10 224 $x 16 -112}
        Select-MakerMaterial 17
        foreach($x in -64,-48,-32,-16){
            Set-MakerBrush 16 6 240 $x 26 -120
        }
        # The stair has a 16-cell intermediate step, then a flush tread.
        foreach($x in 0,32){
            Select-MakerMaterial 18
            $rise=if($x){16}else{32}
            foreach($z in -120,-4){Set-MakerBrush 32 ($rise-6) 8 $x 0 $z}
            Set-MakerBrush 6 ($rise-6) 108 $x 0 -112
            Select-MakerMaterial 17
            Set-MakerBrush 32 6 124 $x ($rise-6) -120
        }
        Invoke-MakerButton 6
        Save-MakerImage 'treads'
        foreach($z in 4,62){
            Select-MakerProfile 0
            Select-MakerMaterial 17
            Set-MakerBrush 64 32 58 0 0 $z
            Invoke-MakerShapeOperation 4 64 4 1 @(64,32,58) @(0,0,$z) "ramp-$z"
        }
        Select-MakerProfile 0
        foreach($z in -120,-4,112){
            Select-MakerMaterial 17
            Set-MakerBrush 14 5 12 -66 126 ($z-2)
            Set-MakerBrush 14 9 12 -66 32 ($z-2)
            Select-MakerMaterial 11
            Set-MakerBrush 2 4 4 -54 114 ($z+2)
        }
        Select-MakerMaterial 18
        Invoke-MakerButton 9
        Set-MakerBrush 5 1 240 -53 31 -120
        Invoke-MakerButton 6
    }
    default { . (Join-Path $PSScriptRoot 'OrganicMaker.ps1') }
}
