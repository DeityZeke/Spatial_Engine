# Assemble the CPU qualification rasters without resampling their pixels.
# .\build-cpu\forest_compare.exe build-cpu/tree-sheet
# .\benchmarks\forest_sheet.ps1 build-cpu/tree-sheet benchmarks/results/wq7
param(
    [Parameter(Mandatory=$true)][string]$Source,
    [Parameter(Mandatory=$true)][string]$Destination
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$Source = (Resolve-Path -LiteralPath $Source).Path
$Destination = [IO.Directory]::CreateDirectory($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)).FullName
$csv = Join-Path $Source 'forest-compare.csv'
$data = Import-Csv -LiteralPath $csv
$culture = [Globalization.CultureInfo]::InvariantCulture

function Write-TreeCaption([string]$Label,[int]$X,[int]$Y,[int]$Size,[string]$Ink,[bool]$Bold=$false) {
    $style = if ($Bold) {[Drawing.FontStyle]::Bold} else {[Drawing.FontStyle]::Regular}
    $font = [Drawing.Font]::new('Segoe UI', $Size, $style, [Drawing.GraphicsUnit]::Pixel)
    $brush = [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($Ink))
    try { $graphics.DrawString($Label,$font,$brush,[single]$X,[single]$Y) }
    finally { $font.Dispose(); $brush.Dispose() }
}
function Set-TreeBlock([int]$X,[int]$Y,[int]$W,[int]$H,[string]$Ink) {
    $brush = [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($Ink))
    try { $graphics.FillRectangle($brush,$X,$Y,$W,$H) }
    finally { $brush.Dispose() }
}

$ink = '#183B39'
$teal = '#236953'
$muted = '#526863'
$line = '#B5CAC0'
$views = [ordered]@{ front = 'Front  /  +Z'; side = 'Side  /  +X'; top = 'Overhead  /  +Y' }
foreach ($view in $views.Keys) {
    $rows = @($data | Where-Object { $_.view -eq $view })
    if ($rows.Count -ne 8) { throw "Expected eight species in $view" }
    $inputImage = [Drawing.Bitmap]::new((Join-Path $Source "forest-$view.bmp"))
    $sheet = [Drawing.Bitmap]::new(2448,2412)
    $graphics = [Drawing.Graphics]::FromImage($sheet)
    try {
        $graphics.Clear([Drawing.Color]::FromArgb(248,248,243))
        $graphics.TextRenderingHint = [Drawing.Text.TextRenderingHint]::AntiAliasGridFit
        Write-TreeCaption 'SPATIAL ENGINE     /     WQ7     /     FOREST STUDY' 48 27 23 $teal $true
        Write-TreeCaption 'Trees before and after voxelization' 43 60 52 $ink $true
        Write-TreeCaption $views[$view] 1295 25 32 $ink $true
        $legend = @('Shared','Source only','Packed only')
        $tones = @('#BCCCC7','#C9431B','#005DB0')
        $positions = @(1300,1560,1880)
        for ($i=0; $i -lt 3; ++$i) {
            Set-TreeBlock $positions[$i] 90 25 25 $tones[$i]
            Write-TreeCaption $legend[$i] ($positions[$i]+38) 83 26 $ink $true
        }
        for ($i=0; $i -lt 8; ++$i) {
            $row=$rows[$i]
            $x=52+1200*($i%2)
            $y=150+540*[math]::Floor($i/2)
            Set-TreeBlock $x $y 1144 2 $line
            Write-TreeCaption $row.species ($x-4) ($y+7) 34 $ink $true
            $score = [double]::Parse($row.iou,$culture)
            Write-TreeCaption (($score*100).ToString('F2',$culture)+'% overlap') ($x+934) ($y+14) 24 $teal $true
            $labels = @('Continuous source','Packed voxels','Silhouette difference')
            for ($j=0; $j -lt 3; ++$j) {
                $left = $x+384*$j
                Write-TreeCaption $labels[$j] ($left-3) ($y+53) 23 $muted
                $crop = [Drawing.Rectangle]::new((448*$j+36),(448*$i),376,448)
                $graphics.DrawImage($inputImage,$left,($y+82),$crop,[Drawing.GraphicsUnit]::Pixel)
            }
        }
        Set-TreeBlock 52 2311 2344 2 $line
        Write-TreeCaption 'Orthographic views at the same model scale above ground. Each projected cell has 16 sample rays. Overlap is the intersection divided by the union.' 48 2324 25 $ink
        Write-TreeCaption 'The diagnostic light is fixed to the camera. The difference maps compare occupied rays only. They exclude color, shading and depth differences.' 48 2360 23 $muted
        $sheet.Save((Join-Path $Destination "forest-$view.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $graphics.Dispose(); $sheet.Dispose(); $inputImage.Dispose() }
}
Copy-Item -LiteralPath $csv -Destination $Destination -Force
