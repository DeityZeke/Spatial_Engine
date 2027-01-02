# Real graphical Maker actions. X runs across the folds, Z along them.
function Add-Pattern($form,$slot,$trim,$spacing,$sx,$sy,$sz,$x,$y,$z,[switch]$Smooth){
    Select-MakerProfile $form
    Select-MakerMaterial $slot
    Set-PartField 123 $spacing
    Set-PartField 124 $trim
    if($Smooth){Invoke-MakerButton 125}
    Set-MakerBrush $sx $sy $sz $x $y $z -Preview
    Show-Stamp "$item-$form"
    Select-MakerProfile 0
}
function Add-Board($paint,$sx,$sy,$sz,$x,$y,$z){
    Select-MakerMaterial $paint
    Set-MakerBrush $sx $sy $sz $x $y $z
}
function Add-Finish {
    Set-MakerLook 2 0 38 1
    Set-PaintField 17 1 57 1
    Set-PaintField 18 1 60 2
}
switch($item){
    linen {
        Select-MakerProfile 1 24
        Add-Pattern 36 19 20 18 90 10 112 -45 0 -56 -Smooth
        Set-MakerLook 2 6 76 0
    }
    cushion {
        Add-Pattern 38 22 19 12 62 16 42 -31 0 -21
        Set-MakerLook 2 6 73 0
    }
    sack {
        Add-Pattern 40 17 18 12 42 57 38 -21 0 -19
        Set-MakerLook 2 6 80 0
    }
    hamper {
        Add-Pattern 39 17 18 5 58 32 46 -29 0 -23
        Select-MakerProfile 15
        Set-MakerWall 3
        Select-MakerMaterial 18
        Set-MakerBrush 56 28 4 -28 32 -2
        Select-MakerProfile 0
        foreach($x in -29,24){Add-Board 17 5 6 6 $x 29 -3}
        Add-Finish
    }
    cot {
        foreach($x in -58,49){
            foreach($z in -114,105){
                $high=if($z -lt 0){92}else{57}
                Add-Board 17 9 $high 9 $x 0 $z
                Add-Board 18 11 3 11 ($x-1) $high ($z-1)
                Add-Board 11 11 2 11 ($x-1) 5 ($z-1)
                Add-Board 11 11 2 11 ($x-1) ($high-3) ($z-1)
            }
            Add-Board 18 6 14 210 ($x+1) 23 -105
            Add-Board 17 8 3 210 $x 28 -105
        }
        foreach($z in -113,106){
            Add-Board 18 98 12 7 -49 25 $z
            $top=if($z -lt 0){80}else{47}
            foreach($x in -45,-33,-21,-9,3,15,27,39){
                Add-Board 17 6 ($top-37) 4 $x 37 ($z+1)
            }
            Add-Board 18 98 6 7 -49 $top $z
            Add-Board 17 98 2 9 -49 ($top+5) ($z-1)
        }
        foreach($z in -103,-73,-43,-13,17,47,77){Add-Board 17 102 4 26 -51 32 $z}
        foreach($z in -104,-52,0,52){Add-Board 19 104 13 52 -52 37 $z}
        Add-Board 19 104 1 208 -52 36 -104
        Add-Pattern 38 19 20 12 82 17 40 -41 50 -100
        Add-Pattern 37 20 19 16 116 24 150 -58 31 -53 -Smooth
        Add-Finish
        Set-PaintField 19 6 63 0
        Set-PaintField 20 6 72 0
    }
    chest {
        Add-Board 18 52 4 88 -26 4 -44
        foreach($x in -25,19){foreach($z in -43,37){Add-Board 18 6 4 6 $x 0 $z}}
        foreach($y in 8,15,22,29){
            foreach($x in -26,22){Add-Board 17 4 6 88 $x $y -44}
            foreach($z in -44,40){Add-Board 17 44 6 4 -22 $y $z}
            Add-Board 18 2 1 88 22 ($y+6) -44
            Add-Board 18 2 1 88 -24 ($y+6) -44
            foreach($z in -43,41){Add-Board 18 44 1 2 -22 ($y+6) $z}
        }
        foreach($y in 6,35){Add-Board 18 54 3 90 -27 $y -45}
        Invoke-MakerButton 10
        Set-MakerBrush 44 31 80 -22 8 -40
        Invoke-MakerButton 8
        Add-Board 18 5 48 88 -26 38 -44
        foreach($y in 44,53,62,71){Add-Board 17 1 8 76 -21 $y -38}
        foreach($z in -32,27){
            Add-Board 5 2 34 5 26 4 $z
            Add-Board 5 2 48 5 -20 38 $z
            Add-Board 11 11 5 7 -27 36 ($z-1)
            foreach($y in 10,28){Add-Board 11 1 3 3 28 $y ($z+1)}
        }
        Add-Board 11 3 12 14 26 24 -7
        Add-Board 4 2 5 2 29 27 -1
        Add-Board 11 2 6 10 -21 80 -5
        Invoke-MakerShapeOperation 1 4 3 2 @(5,48,88) @(-26,38,-44)
        Invoke-MakerShapeOperation 1 4 4 2 @(5,48,88) @(-26,38,-44)
        Select-MakerProfile 0 70
        Add-Finish
    }
    hutch {
        foreach($z in -48,42){
            foreach($x in -20,14){Add-Board 17 6 140 6 $x 0 $z}
            Add-Board 18 30 128 4 -15 10 ($z+1)
        }
        foreach($z in -42,-28,-14,0,14,28){Add-Board 17 3 127 13 -20 11 $z}
        foreach($y in 8,53,80,107,135){Add-Board 18 40 4 90 -20 $y -45}
        foreach($y in 10,54,81,108,136){Add-Board 17 3 2 94 19 $y -47}
        foreach($z in -41,1){
            Add-Board 18 4 40 40 15 12 $z
            Add-Board 17 2 31 31 19 16 ($z+4)
            foreach($y in 14,47){Add-Board 18 3 3 36 19 $y ($z+2)}
        }
        foreach($z in -10,6){
            Add-Board 11 4 5 5 21 31 $z
            Add-Board 9 2 7 7 24 30 ($z-1)
        }
        Add-Board 18 44 4 100 -22 139 -50
        Add-Board 17 48 3 104 -24 143 -52
        Invoke-MakerShapeOperation 1 3 0 0 @(48,3,104) @(-24,143,-52)
        Select-MakerProfile 0 70
        foreach($y in 57,60){
            Add-Board 19 26 2 32 -12 $y 4
            Add-Board 20 26 1 32 -12 ($y+2) 4
        }
        Add-Pattern 36 19 20 8 26 5 32 -12 63 4
        Add-Finish
        Set-PaintField 19 6 66 0
        Set-PaintField 20 6 66 0
    }
    chisel {
        New-TurnedForm '5/0 6/0 7/0 7/0 7/0 7/0 7/0 7/0 8/0 8/0 8/0 8/0 8/0 8/0 8/0 8/0 8/0 8/0 8/0 7/0 7/0 7/0 7/0 7/0 7/0 7/0 7/0 6/0 6/0 6/0 6/0 6/0 6/0 5/0 5/0 5/0 5/0' 8 36 2 18
        Select-MakerProfile 13
        Select-MakerMaterial 11
        Set-MakerBrush 12 5 12 -6 36 -6
        Select-MakerMaterial 5
        Set-MakerBrush 8 8 8 -4 41 -4
        Select-MakerProfile 0
        Add-Board 4 6 29 16 -3 49 -8
        Add-Board 7 6 10 16 -3 78 -8
        Invoke-MakerShapeOperation 3 10 4 1 @(6,10,16) @(-3,78,-8) "$item-edge"
        Select-MakerProfile 0 70
        Add-Finish
        Set-PaintField 18 1 66 1
    }
    default {throw "Unknown design $item"}
}
