param([string]$TargetRoot = 'E:/CelestAbyss_UE/CelestAbyss')

$ErrorActionPreference = 'Stop'
$TargetRoot = (Resolve-Path -LiteralPath $TargetRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $TargetRoot 'CelestAbyss.uproject') -PathType Leaf)) {
    throw 'Expected the CelestAbyss game project.'
}

$folder = 'Creatures/WorldBosses/ArmoredDragon'
$source = Join-Path $PSScriptRoot "FrontendApiHost/Content/$folder"
$target = Join-Path $TargetRoot "Content/$folder"
$packages = @(
    'SM_Dracolith.uasset',
    'M_ArmoredDragon.uasset', 'MI_ArmoredDragon_SofterHighlights.uasset',
    'T_ArmoredDragon_BaseColor.uasset', 'T_ArmoredDragon_Normal.uasset',
    'T_ArmoredDragon_Metallic.uasset', 'T_ArmoredDragon_Roughness.uasset',
    'Lookdev/L_ArmoredDragonReview.umap'
)
if (Test-Path -LiteralPath (Join-Path $source 'SM_ArmoredDragon.uasset')) {
    $packages += 'SM_ArmoredDragon.uasset'
}

$hashes = @{}
foreach ($package in $packages) {
    $hashes[$package] = (Get-FileHash -LiteralPath (Join-Path $source $package)).Hash
}

$backupRoot = Join-Path $TargetRoot ('Saved/ArmoredDragonBackup/' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
foreach ($package in $packages) {
    $destination = Join-Path $target $package
    if (Test-Path -LiteralPath $destination) {
        if ((Get-FileHash -LiteralPath $destination).Hash -eq $hashes[$package]) { continue }
        $backup = Join-Path $backupRoot $package
        New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null
        Copy-Item -LiteralPath $destination -Destination $backup
    }
    New-Item -ItemType Directory -Path (Split-Path $destination) -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $source $package) -Destination $destination -Force
    if ((Get-FileHash -LiteralPath $destination).Hash -ne $hashes[$package]) {
        throw "Hash mismatch: $destination"
    }
}
Write-Output "Verified $($packages.Count) Armored Dragon packages in $target."
