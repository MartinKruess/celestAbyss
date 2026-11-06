# Legacy entry point: the plugin is released as one tested unit.
param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
& (Join-Path $PSScriptRoot 'InstallFrontendPlugin.ps1') -TargetRoot $TargetRoot
