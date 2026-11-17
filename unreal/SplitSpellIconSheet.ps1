param(
    [string]$SourcePath=(Join-Path $PSScriptRoot 'UI\Icons\Skills\SpellSet01\Source\spell-icons-source.png'),
    [string]$OutputDirectory=(Join-Path $PSScriptRoot 'UI\Icons\Skills\SpellSet01')
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$source=[System.Drawing.Bitmap]::FromFile($SourcePath)
try {
    if($source.Width -ne 1536 -or $source.Height -ne 1024){throw 'Expected the original 1536x1024 six-icon sheet.'}
    # The drawn frames are not a regular 512px grid. Include each complete frame,
    # then centre it on black padding; never stretch or resample the source pixels.
    $entries=@(
        @{number=221;name='Windschlitzer';file='windschlitzer-221.png';x=8;y=5;width=496;height=482},
        @{number=49;name='Feuerball';file='feuerball-049.png';x=520;y=5;width=496;height=482},
        @{number=69;name='Kugelblitz';file='kugelblitz-069.png';x=1032;y=5;width=496;height=482},
        @{number=68;name='Kristallisierte Wassersphäre';file='kristallisierte-wassersphaere-068.png';x=8;y=504;width=496;height=499},
        @{number=231;name='Luminus';file='luminus-231.png';x=520;y=504;width=496;height=499},
        @{number=104;name='Seelenqual';file='seelenqual-104.png';x=1032;y=504;width=496;height=499}
    )
    New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null
    foreach($entry in $entries){
        $entry.paddingX=[int][Math]::Floor((512-$entry.width)/2)
        $entry.paddingY=[int][Math]::Floor((512-$entry.height)/2)
        $destination=Join-Path $OutputDirectory $entry.file
        if(Test-Path -LiteralPath $destination){throw "Output already exists: $destination"}
        $rectangle=[System.Drawing.Rectangle]::new($entry.x,$entry.y,$entry.width,$entry.height)
        $cropped=$source.Clone($rectangle,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $output=[System.Drawing.Bitmap]::new(512,512,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $graphics=[System.Drawing.Graphics]::FromImage($output)
        try {
            $graphics.Clear([System.Drawing.Color]::Black)
            $graphics.DrawImageUnscaled($cropped,$entry.paddingX,$entry.paddingY)
            $output.Save($destination,[System.Drawing.Imaging.ImageFormat]::Png)
        } finally {$graphics.Dispose();$output.Dispose();$cropped.Dispose()}
        $saved=[System.Drawing.Bitmap]::FromFile($destination)
        try {
            for($y=0;$y -lt $entry.height;$y++){
                for($x=0;$x -lt $entry.width;$x++){
                    if($saved.GetPixel($entry.paddingX+$x,$entry.paddingY+$y).ToArgb() -ne $source.GetPixel($entry.x+$x,$entry.y+$y).ToArgb()){
                        throw "Pixel mismatch: $($entry.file) at $x,$y"
                    }
                }
            }
        } finally {$saved.Dispose()}
        $entry.sha256=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
        Write-Output "$($entry.name): 512x512 PNG; original pixels verified."
    }
    @{source='Source/spell-icons-source.png';sourceSha256=(Get-FileHash -LiteralPath $SourcePath -Algorithm SHA256).Hash;outputSize=512;method='Exact frame crop, centred black padding, no resampling';icons=$entries}|
        ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $OutputDirectory 'icons.json') -Encoding utf8
} finally {$source.Dispose()}
