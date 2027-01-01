# Native strokes through the public Maker desktop. Paint overrides share the
# selected base pattern but follow the stock of the individual member.
function Set-PaintField($slot,$family,$strength,$axis){
    Select-MakerMaterial $slot
    Select-MakerProfile $family 76
    Select-MakerProfile $axis 78
    Set-PartField 117 $strength
    Invoke-MakerButton 81
    Invoke-MakerButton 82
}
switch($item) {
    chair {
        # The low stool already has an apron, stretchers and a shaped seat.
        Select-MakerMaterial 18
        foreach($x in -17,12){
            Set-MakerBrush 5 54 5 $x 57 -18
            Select-MakerMaterial 11
            Set-MakerBrush 5 2 5 $x 111 -18
            Select-MakerMaterial 18
        }
        Select-MakerMaterial 17
        foreach($y in 72,100){Set-MakerBrush 24 6 4 -12 $y -18}
        foreach($x in -9,-2,5){Set-MakerBrush 4 22 2 $x 78 -17}
        Select-MakerMaterial 11
        foreach($x in -16,13){foreach($y in 73,101){Set-MakerBrush 3 3 1 $x $y -13}}
        Invoke-MakerButton 6
        Set-MakerLook 1 0 42 2
        Set-PaintField 18 1 53 1
        Set-PaintField 11 4 15 0
    }
    crate {
        Select-MakerMaterial 18
        foreach($x in -27,23){foreach($z in -19,15){Set-MakerBrush 4 36 4 $x 0 $z}}
        Select-MakerMaterial 17
        foreach($z in -15,-5,5){Set-MakerBrush 54 3 10 -27 1 $z}
        foreach($y in 1,10,19,28){
            foreach($z in -19,16){Set-MakerBrush 46 7 3 -23 $y $z}
            foreach($x in -27,24){
                if($y -eq 28){
                    foreach($z in -15,7){Set-MakerBrush 3 7 8 $x $y $z}
                    Set-MakerBrush 3 2 14 $x 33 -7
                }else{Set-MakerBrush 3 7 30 $x $y -15}
            }
        }
        Select-MakerMaterial 10
        foreach($x in -26,24){foreach($z in -20,19){foreach($y in 3,30){Set-MakerBrush 2 2 1 $x $y $z}}}
        Set-MakerLook 1 0 46 2
        Set-PaintField 18 1 58 1
        Set-PaintField 10 4 20 2
    }
    mallet {
        # Octagonal end faces, metal hoops and narrow throat.
        Select-MakerMaterial 17
        Set-MakerBrush 32 14 14 -16 0 -7
        foreach($corner in 1..4){Invoke-MakerShapeOperation 1 3 $corner 2 @(32,14,14) @(-16,0,-7)}
        Select-MakerProfile 0
        Select-MakerMaterial 10
        Invoke-MakerButton 9
        foreach($x in -13,11){Set-MakerBrush 2 14 14 $x 0 -7}
        Select-MakerProfile 13
        Select-MakerMaterial 18
        Set-MakerBrush 6 34 6 -3 14 -3
        Select-MakerMaterial 11
        Set-MakerBrush 8 3 8 -4 48 -4
        Set-MakerBrush 8 4 8 -4 14 -4
        Select-MakerMaterial 18
        Set-MakerBrush 8 1 8 -4 51 -4
        Set-MakerLook 1 0 48
        Set-PaintField 18 1 56 1
        Set-PaintField 10 4 16 0
    }
    caddy {
        New-TurnedForm '9/0 10/0 11/8 12/9 12/10 12/10 12/10 12/10 12/10 12/10 12/10 12/10 12/10 12/10 12/10 12/10 12/10 11/9 10/8 10/8 10/8' 12 20 3 19
        foreach($j in 1,4,14,18){Paint-Course 12 $j 20}
        Select-MakerProfile 13
        Select-MakerMaterial 18
        Set-MakerBrush 22 2 22 -11 20 -11
        Select-MakerMaterial 17
        Set-MakerBrush 20 1 20 -10 22 -10
        Select-MakerMaterial 11
        Set-MakerBrush 4 3 4 -2 23 -2
        Set-MakerBrush 6 2 6 -3 26 -3
        Set-MakerLook 1 0 22
        Set-PaintField 18 1 60 0
        Set-PaintField 11 4 18 1
    }
    {$_ -in 'shale','spire','cobble'} {
        $dims=switch($item){shale {46,13,36,61} spire {32,52,32,178} cobble {24,21,24,44}}
        Select-MakerMaterial 6
        Select-MakerProfile 25
        Set-PartField 116 $dims[3]
        Set-MakerBrush $dims[0] $dims[1] $dims[2] 0 0 0 -Preview
        Show-Stamp "$item-rock"
        if($item -eq 'shale'){
            Select-MakerProfile 0
            Invoke-MakerButton 9
            Select-MakerMaterial 21
            Set-MakerBrush 33 2 36 0 11 0
            Set-MakerBrush 11 1 20 33 12 4
        }
        if($item -eq 'cobble'){Invoke-MakerShapeOperation 6 1 0 0 @(24,21,24) @(0,0,0) 'worn'}
        Set-MakerLook 2 2 72 1
        if($item -eq 'shale'){Set-PaintField 21 5 77 0}
    }
    default {. (Join-Path $PSScriptRoot 'OrchardMaker.ps1')}
}
