# These actions operate the same Maker brushes and finish controls as the porch.
switch($item){
    {$_ -in 'lobed','serrate','quill','cupped','rush'} {
        Select-MakerProfile 1 24
        Select-MakerMaterial 22
        $dims=switch($item){
            lobed {32,2,16}
            serrate {24,2,12}
            quill {26,2,4}
            cupped {20,2,10}
            rush {36,2,6}
        }
        Select-MakerProfile 22
        if($item -in 'cupped','rush'){Select-MakerProfile 21}
        if($item -eq 'cupped'){Select-MakerMaterial 19}
        Set-MakerBrush @dims 0 0 0 -Preview
        Show-Stamp "$item-outline"
        Select-MakerProfile 0
        if($item -in 'lobed','serrate'){
            Invoke-MakerButton 10
            foreach($x in $(if($item -eq 'lobed'){6,12,18,24}else{6,10,14,18})){
                $depth=if($item -eq 'lobed'){if($x -eq 6 -or $x -eq 24){6}else{4}}else{2}
                $width=if($item -eq 'lobed'){2}else{1}
                Set-MakerBrush $width 1 $depth $x 0 0
                Set-MakerBrush $width 1 $depth $x 0 ($dims[2]-$depth)
            }
            Invoke-MakerButton 8
        }
        if($item -ne 'cupped'){
            Invoke-MakerButton 9
            Select-MakerMaterial 21
            Set-MakerBrush ($dims[0]-4) 2 2 0 0 ($dims[2]/2-1)
        }
        Invoke-MakerButton 6
        Set-MakerLook 1 5 36 0
    }
    {$_ -in 'porcelain','pinched'} {
        # A common foot and neck. Hand shaping lowers one rim sector
        # and raises a slip trail on one shoulder only.
        New-TurnedForm '11/0 12/0 12/9 12/9 13/10 14/11 15/12 16/13 16/13 16/13 16/13 16/13 16/13 16/13 16/13 15/12 14/11 13/10 12/9 11/8 11/8 11/8 12/9 13/10 13/10 13/10' 16 25 5 19
        foreach($j in 1,6,13,14,23){Paint-Course 16 $j 20}
        if($item -eq 'pinched'){
            Invoke-MakerButton 10
            Set-MakerBrush 16 1 16 0 24 0
            Invoke-MakerButton 8
            Select-MakerMaterial 20
            foreach($z in -3,0,3){
                Set-MakerBrush 1 3 2 16 (9-[math]::Abs($z)) $z
                Set-MakerBrush 1 2 2 16 (9-[math]::Abs($z)) ($z-1)
            }
        }else{
            Invoke-MakerShapeOperation 6 1 0 0 @(32,8,32) @(-16,6,-16) 'glaze'
        }
        Set-MakerLook 1 3 26 1
    }
    bench {
        Select-MakerMaterial 18
        foreach($x in -57,49){
            foreach($z in -18,10){Set-MakerBrush 8 51 8 $x 0 $z}
            Set-MakerBrush 10 7 40 ($x-1) 44 -20
            Set-MakerBrush 8 5 22 $x 12 -11
        }
        Set-MakerBrush 118 5 5 -59 12 -2
        Set-MakerBrush 102 6 5 -51 43 -2
        Select-MakerMaterial 17
        foreach($z in -22,-7,8){
            Select-MakerProfile 0 70
            Set-MakerBrush 132 5 14 -66 51 $z
            foreach($c in 1..4){Invoke-MakerShapeOperation 1 2 $c 0 @(132,5,14) @(-66,51,$z)}
        }
        Select-MakerProfile 0 70
        Select-MakerMaterial 11
        foreach($x in -54,52){foreach($z in -16,-1,14){Set-MakerBrush 2 1 2 $x 56 $z}}
        Invoke-MakerButton 6
        Set-MakerLook 1 0 46 2
        Set-PaintField 18 1 58 1
        Set-PaintField 11 4 15 2
    }
    dish {
        New-TurnedForm '10/0 11/0 11/8 12/9 13/10 14/11 15/12 16/13 17/14 18/15 18/16 18/16' 18 11 5 19
        foreach($j in 0,5,8,10){Paint-Course 18 $j 20}
        Set-MakerLook 1 3 22 1
    }
    bottle {
        New-TurnedForm '7/0 8/0 8/6 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 9/7 8/6 7/5 6/4 5/3 4/2 4/2 4/2 4/2 4/2 4/2 4/2 5/2 5/2 5/2 4/2' 9 32 2 20 24
        foreach($j in 3,14,15,17,29){Paint-Course 9 $j 19}
        Set-MakerLook 1 3 28 1
    }
    shelf {
        Select-MakerMaterial 18
        foreach($x in -41,35){
            foreach($z in -14,8){Set-MakerBrush 6 79 6 $x 0 $z}
            Set-MakerBrush 6 66 18 $x 9 -9
            Set-MakerBrush 8 4 30 ($x-1) 78 -15
        }
        foreach($y in 10,40,70){
            Select-MakerMaterial 18
            Set-MakerBrush 70 9 3 -35 $y 10
            Select-MakerMaterial 17
            Set-MakerBrush 76 4 26 -38 $y -13
            Select-MakerMaterial 11
            foreach($x in -39,37){Set-MakerBrush 2 2 2 $x ($y+1) -15}
        }
        Select-MakerMaterial 17
        Set-MakerBrush 88 4 32 -44 82 -16
        foreach($c in 1..4){Invoke-MakerShapeOperation 1 2 $c 0 @(88,4,32) @(-44,82,-16)}
        Set-MakerLook 1 0 46 2
        Set-PaintField 18 1 58 1
        Set-PaintField 11 4 15 2
    }
    tack {
        Select-MakerMaterial 4
        Set-MakerBrush 16 5 6 -8 0 -3
        Set-MakerBrush 6 4 4 -12 1 -2
        Select-MakerMaterial 11
        Set-MakerBrush 3 6 6 8 0 -3
        Select-MakerProfile 13
        Set-MakerBrush 6 4 6 -3 5 -3
        Select-MakerMaterial 18
        Set-MakerBrush 4 16 4 -2 9 -2
        Set-MakerBrush 6 14 6 -3 24 -3
        Set-MakerBrush 8 3 8 -4 38 -4
        Select-MakerMaterial 11
        Set-MakerBrush 6 2 6 -3 24 -3
        Set-MakerLook 1 0 28 1
        Set-PaintField 18 1 57 1
        Set-PaintField 11 4 15 2
    }
    cultivator {
        Select-MakerMaterial 4
        Set-MakerBrush 18 3 4 -9 13 -2
        foreach($x in -9,-1,7){
            Set-MakerBrush 2 12 3 $x 1 -1
            Set-MakerBrush 2 2 6 $x 0 -5
        }
        Select-MakerProfile 13
        Set-MakerBrush 4 9 4 -2 16 -2
        Select-MakerMaterial 11
        Set-MakerBrush 6 3 6 -3 24 -3
        Select-MakerMaterial 18
        Set-MakerBrush 6 19 6 -3 27 -3
        Set-MakerBrush 8 3 8 -4 46 -4
        Select-MakerMaterial 10
        Set-MakerBrush 6 1 6 -3 49 -3
        Invoke-MakerButton 6
        Set-MakerLook 1 0 28 1
        Set-PaintField 18 1 57 1
    }
    default {. (Join-Path $PSScriptRoot 'StoneMaker.ps1')}
}
