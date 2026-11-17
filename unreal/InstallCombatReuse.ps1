param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
& (Join-Path $PSScriptRoot 'InstallFrontendPlugin.ps1') -TargetRoot $TargetRoot
