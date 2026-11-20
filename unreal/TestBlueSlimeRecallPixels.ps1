param([string]$CaptureDirectory=(Join-Path (Split-Path $PSScriptRoot) 'tmp/blue-recall-surface-review'))
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$rows=@()
foreach($view in @('front','side','rear')){
 $empty=[Drawing.Bitmap]::new((Join-Path $CaptureDirectory ($view+'-empty.png')))
 try {
  $counts=@()
  foreach($progress in @('0.0','0.25','0.5','0.75','1.0')){
   $bmp=[Drawing.Bitmap]::new((Join-Path $CaptureDirectory ($view+'-'+$progress+'.png')))
   try {
    $count=0
    for($y=0;$y -lt 256;$y++){for($x=0;$x -lt 256;$x++){
     $a=$bmp.GetPixel($x,$y);$b=$empty.GetPixel($x,$y)
     if([Math]::Abs([int]$a.R-[int]$b.R) -gt 3 -or [Math]::Abs([int]$a.G-[int]$b.G) -gt 3 -or [Math]::Abs([int]$a.B-[int]$b.B) -gt 3){$count++}
    }}
    $counts+=$count
   } finally {$bmp.Dispose()}
  }
  $pass=$counts[0] -gt 100 -and $counts[1] -gt 0 -and $counts[1] -lt $counts[0] -and $counts[2] -gt 0 -and $counts[2] -lt $counts[1] -and $counts[3] -gt 0 -and $counts[3] -lt $counts[2] -and $counts[4] -eq 0
  $rows+=[pscustomobject]@{view=$view;visiblePixels=$counts;passed=$pass}
 } finally {$empty.Dispose()}
}
$rows | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $CaptureDirectory 'pixel-check.json')
$rows | Format-Table -AutoSize
if(@($rows | Where-Object {!$_.passed}).Count){throw 'Recall coverage regression failed'}
Write-Output 'Recall coverage decreases to zero from all three views.'
