# Invoked through the visible Maker. Profile 23 uses a set of stations
# at consecutive layer boundaries. 75..80 operate on appearance only.
function Set-MakerLook($style,$family,$strength,$repeat=1,$axis=0) {
    Select-MakerProfile $style 75
    Select-MakerProfile $family 76
    Set-PartField 117 $strength
    Select-MakerProfile $repeat 77
    Select-MakerProfile $axis 78
    Invoke-MakerButton 79
}
function New-TurnedForm($radii,$radius,$levels,$station,$slot,$style=23) {
    Select-MakerMaterial $slot
    Select-MakerProfile $style
    Set-MakerWall $station
    if(![MakerUI]::SetWindowText([MakerUI]::GetDlgItem($h,115),$radii)){throw 'Turned radius pairs'}
    Set-MakerBrush (2*$radius) $levels (2*$radius) (-$radius) 0 (-$radius) -Preview
    Show-Stamp "$item-profile"
    Invoke-MakerButton 6
    Invoke-MakerButton 16
    Save-MakerImage "$item-side"
    Invoke-MakerButton 19
}
function Paint-Course($r,$y,$slot){
    Select-MakerProfile 0
    Invoke-MakerButton 9
    Select-MakerMaterial $slot
    Set-MakerBrush (2*$r) 1 (2*$r) (-$r) $y (-$r)
    Invoke-MakerButton 8
}
function Add-Bloom([int]$x,[int]$y,[int]$z,$pink) {
    Select-SavedPart 'shoot'
    Set-MakerBrush 1 1 1 ($x-4) $y ($z-1)
    Select-MakerProfile 0
    Select-MakerMaterial 21
    Set-MakerBrush 2 1 1 ($x+2) ($y+16) ($z+1)
    Set-MakerBrush 2 1 1 ($x-4) ($y+34) ($z+1)
    Select-SavedPart 'sprig'
    Set-MakerBrush 1 1 1 ($x+4) ($y+16) ($z-2)
    Invoke-MakerButton 62
    Set-MakerBrush 1 1 1 ($x-19) ($y+34) ($z-2)
    Select-SavedPart 'corolla'
    if($pink){
        Select-MakerMaterial 23
        Invoke-MakerButton 63
    }
    Set-MakerBrush 1 1 1 ($x-14) ($y+56) ($z-14) -Preview
    Show-Stamp "$item-bloom"
    Select-MakerProfile 13
    Select-MakerMaterial 15
    Set-MakerBrush 8 1 8 ($x-4) ($y+57) ($z-4)
    Select-MakerMaterial 24
    Select-MakerProfile 17
    Set-MakerWall 2
    Set-MakerBrush 8 1 8 ($x-4) ($y+58) ($z-4)
}
switch($item){
    turned {
        New-TurnedForm '9/0 9/0 10/7 11/8 12/9 13/10 14/11 15/12 16/13 17/14 18/15 18/16 18/16 18/16' 18 13 4 19
        Paint-Course 18 0 20
        Paint-Course 18 11 20
        Paint-Course 18 12 20
        Invoke-MakerShapeOperation 6 1 0 0 @(36,3,36) @(-18,10,-18) 'lip'
        Set-MakerLook 1 3 34 0
    }
    urn {
        New-TurnedForm '8/0 9/0 10/7 11/8 12/9 13/10 14/11 15/12 15/12 15/12 15/12 15/12 14/11 13/10 12/9 11/8 10/7 9/6 8/5 8/5 8/5 8/5 9/6 9/6' 15 23 2 20
        foreach($j in 1,8,10,21){Paint-Course 15 $j 19}
        Set-MakerLook 4 3 52 1
    }
    wax {
        New-TurnedForm '8/0 9/0 10/0 9/0 8/0 7/0 6/0 5/0 5/0 6/0 7/0 8/0 8/0' 10 12 2 10
        Paint-Course 10 2 11
        Paint-Course 10 10 11
        Select-MakerProfile 13
        Select-MakerMaterial 19
        Set-MakerBrush 12 22 12 -6 12 -6
        Select-MakerProfile 0
        Select-MakerMaterial 8
        Set-MakerBrush 2 3 2 -1 34 -1
        Set-MakerLook 1 0 23
    }
    {$_ -in 'slate','granite','pebble'} {
        Select-MakerMaterial 6
        Select-MakerProfile 25
        $dims=switch($item){slate {48,20,40,117} granite {36,33,36,83} pebble {28,17,28,39}}
        Set-PartField 116 $dims[3]
        Set-MakerBrush $dims[0] $dims[1] $dims[2] 0 0 0 -Preview
        Show-Stamp "$item-cuts"
        if($item -eq 'pebble'){Invoke-MakerShapeOperation 6 1 1 0 @(28,17,28) @(0,0,0) 'erosion'}
        Set-MakerLook 2 2 78 1
    }
    shoot {
        Select-MakerProfile 1 24
        Select-MakerProfile 26
        Select-MakerMaterial 21
        Set-MakerBrush 8 56 2 0 0 0
    }
    sprig {
        Select-MakerProfile 1 24
        Select-MakerProfile 27
        Select-MakerMaterial 22
        Set-MakerBrush 15 6 6 0 0 0
    }
    corolla {
        Select-MakerProfile 1 24
        Select-MakerProfile 28
        Select-MakerMaterial 19
        Set-MakerBrush 28 2 28 0 0 0
        Invoke-MakerButton 6
        Invoke-MakerButton 18
        Save-MakerImage 'radial'
        Invoke-MakerButton 19
    }
    {$_ -in 'daisy','aster','meadow'} {
        Select-MakerProfile 1 24
        Select-MakerProfile 13
        Select-MakerMaterial 18
        if($item -eq 'meadow'){
            Set-MakerBrush 68 3 68 -34 0 -34
            Add-Bloom -17 3 6 $false
            Add-Bloom 16 3 -5 $true
        }else{
            Select-MakerMaterial 20
            Set-MakerBrush 14 2 14 -7 0 -7
            Select-MakerMaterial 19
            Set-MakerBrush 16 6 16 -8 2 -8
            Select-MakerMaterial 20
            Select-MakerProfile 14
            Set-MakerWall 2
            Set-MakerBrush 18 3 18 -9 8 -9
            Select-MakerProfile 13
            Select-MakerMaterial 18
            Set-MakerBrush 14 3 14 -7 8 -7
            Add-Bloom 0 11 0 ($item -eq 'aster')
        }
        Set-MakerLook 6 5 31 0
    }
    grain {
        foreach($z in -16,0){
            Select-MakerMaterial $(if($z){17}else{18})
            Set-MakerBrush 64 6 16 -32 0 $z
        }
        Invoke-MakerButton 6
        foreach($mode in 0,1,2,3,4,5,6){
            Set-MakerLook $mode 1 62
            Save-MakerImage "grain-$mode"
        }
        Set-MakerLook 1 1 55
    }
    default {. (Join-Path $PSScriptRoot 'GardenMaker.ps1')}
}
