param([string]$CaptureDirectory=(Join-Path (Split-Path $PSScriptRoot) 'tmp/blue-portal-surface-review'))
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$results=@()
foreach($view in @('front','side','rear')){
 $empty=[Drawing.Bitmap]::new((Join-Path $CaptureDirectory ($view+'-empty.png')))
 try {
  foreach($phase in @('behind','crossing','outside')){
   $counts=@()
   foreach($label in @('full','clipped')){
    $bmp=[Drawing.Bitmap]::new((Join-Path $CaptureDirectory ($view+'-'+$phase+'-'+$label+'.png')))
    try {
     if($bmp.Width -ne 256 -or $bmp.Height -ne 256){throw 'Unexpected capture dimensions'}
     $count=0
     for($y=0;$y -lt 256;$y++){for($x=0;$x -lt 256;$x++){
      $a=$bmp.GetPixel($x,$y);$b=$empty.GetPixel($x,$y)
      if([Math]::Abs([int]$a.R-[int]$b.R) -gt 3 -or [Math]::Abs([int]$a.G-[int]$b.G) -gt 3 -or [Math]::Abs([int]$a.B-[int]$b.B) -gt 3){$count++}
     }}
     $counts+=$count
    } finally {$bmp.Dispose()}
   }
   $full,$clipped=$counts
   $pass=$full -gt 100 -and $(switch($phase){
    'behind' {$clipped -eq 0}
    'crossing' {$clipped -gt 0 -and $clipped -lt $full}
    'outside' {$clipped -eq $full}
   })
   $results+=[pscustomobject]@{view=$view;phase=$phase;full=$full;clipped=$clipped;passed=$pass}
  }
 } finally {$empty.Dispose()}
}
$results | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $CaptureDirectory 'pixel-check.json')
$results | Format-Table -AutoSize
if(@($results | Where-Object {!$_.passed}).Count){throw 'Portal surface pixel regression failed'}
Write-Output 'All nine front/side/rear portal pixel comparisons passed.'
