param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$TargetRoot=(Resolve-Path -LiteralPath $TargetRoot).Path
. (Join-Path $PSScriptRoot 'FrontendRelease.ps1')
Assert-FrontendRelease
$assets=@('Combat/Animations/Rogue/Locomotion/A_Rogue_FieldRun.uasset','Combat/World/BP_WeaponTransitionZone.uasset')
$backup=Join-Path $TargetRoot ('Saved/WeaponTransitionBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$jobs=@(foreach($asset in $assets){
    $source=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$asset)
    @{source=$source;target=(Join-Path $TargetRoot ('Content/'+$asset));relative=$asset;sha256=(Get-FileHash -LiteralPath $source).Hash}
})
# The shared installer checks the project, live processes, source and native proofs.
& (Join-Path $PSScriptRoot 'InstallFrontendPlugin.ps1') -TargetRoot $TargetRoot
foreach($job in $jobs){
    if(Test-Path -LiteralPath $job.target){
        $saved=Join-Path $backup ('Content/'+$job.relative)
        New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null
        Copy-Item -LiteralPath $job.target -Destination $saved
    }
    New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
    Copy-Item -LiteralPath $job.source -Destination $job.target -Force
    if((Get-FileHash -LiteralPath $job.target).Hash -ne $job.sha256){throw 'Installed weapon-zone asset differs.'}
}
$config=Join-Path $TargetRoot 'Config/DefaultGame.ini'
$settings=Get-Content -LiteralPath $config
$cook=@('+DirectoriesToAlwaysCook=(Path="/Game/Combat/Animations/Rogue/Locomotion")','+DirectoriesToAlwaysCook=(Path="/Game/Combat/World")')
$missing=@($cook | Where-Object {$_ -notin $settings})
if($missing.Count){
    New-Item -ItemType Directory -Path (Join-Path $backup 'Config') -Force | Out-Null
    Copy-Item -LiteralPath $config -Destination (Join-Path $backup 'Config/DefaultGame.ini')
    Add-Content -LiteralPath $config -Value (@('', '[/Script/UnrealEd.ProjectPackagingSettings]')+$missing)
}
@{backup=$backup;files=$jobs;installedAtUtc=[DateTime]::UtcNow.ToString('o')} | ConvertTo-Json -Depth 5 |
    Set-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'tmp/weapon-transition-installed.json')
Write-Output 'Weapon transition plugin and two assets installed and verified.'
