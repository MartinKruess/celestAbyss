param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected target'}
$running=@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe' OR Name = 'UnrealEditor-Cmd.exe'" | Where-Object {$_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($targetRoot)})
if($running.Count){throw 'Target project is running'}
. (Join-Path $PSScriptRoot 'FrontendRelease.ps1')
Assert-FrontendRelease
$sourceRoot=[IO.Path]::GetFullPath((Join-Path $repoRoot 'unreal/Plugins/CelestFrontendApi/Source'))
$descriptor = 'Plugins/CelestFrontendApi/CelestFrontendApi.uplugin'
$jobs=@(@{source=(Join-Path $PSScriptRoot $descriptor);relative=$descriptor})
foreach($file in Get-ChildItem -LiteralPath $sourceRoot -File -Recurse){
 $relative='Plugins/CelestFrontendApi/Source/'+[IO.Path]::GetRelativePath($sourceRoot,$file.FullName)
 $jobs+=@{source=$file.FullName;relative=$relative}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}
}
foreach($name in Get-SlimePoisonAssetNames){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/Creatures/Slimes/Poison/'+$name));relative=('Content/Creatures/Slimes/Poison/'+$name)}
}
foreach($name in Get-SlimePetAssetNames){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/Creatures/Slimes/Pets/'+$name));relative=('Content/Creatures/Slimes/Pets/'+$name)}
}
foreach($name in Get-SummonProfileAssetNames){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/Creatures/Summoning/'+$name));relative=('Content/Creatures/Summoning/'+$name)}
}
foreach($name in Get-KnightShieldAssetNames){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/Combat/Animations/Shield/'+$name));relative=('Content/Combat/Animations/Shield/'+$name)}
}
foreach($name in Get-SlimePortraitAssetNames){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/UI/Icons/Inventory/'+$name));relative=('Content/UI/Icons/Inventory/'+$name)}
}
foreach($name in Get-AssignedItemAssetNames){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/UI/Icons/Items/Assigned/'+$name));relative=('Content/UI/Icons/Items/Assigned/'+$name)}
}
foreach($path in Get-RelocatedGreatswordAnimationPaths){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/'+$path));relative=('Content/'+$path)}
}
foreach($path in Get-IceLanceV2AssetPaths){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/'+$path));relative=('Content/'+$path)}
}
foreach($path in ((Get-IceVineAssetPaths)+(Get-HealerIceAssetPaths)+(Get-HealerSkillAssetPaths)+(Get-DruidSkillAssetPaths)+(Get-LightmageSkillAssetPaths)+(Get-HerbalistSkillAssetPaths)+(Get-MageEnergyLoopAssetPaths))){
 $jobs+=@{source=(Join-Path $repoRoot ('unreal/FrontendApiHost/Content/'+$path));relative=('Content/'+$path)}
}
$changed=@()
foreach($job in $jobs){
 $source=Get-Item -LiteralPath $job.source
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target outside project'}
 $job.sha256=(Get-FileHash -LiteralPath $job.source).Hash
 if(!(Test-Path -LiteralPath $job.target) -or (Get-FileHash -LiteralPath $job.target).Hash -ne $job.sha256){$changed+=$job}
}
$engineConfig=Join-Path $targetRoot 'Config/DefaultEngine.ini'
$configText=Get-Content -LiteralPath $engineConfig -Raw
$collisionLine=(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Config/CelestProjectileCollision.ini'))[1]
$existingChannels=@($configText -split "`r?`n" | Where-Object {$_ -match '^\+DefaultChannelResponses=.*Channel=ECC_GameTraceChannel18[,)]'})
if(@($existingChannels | Where-Object {$_.Trim() -cne $collisionLine.Trim()}).Count){throw 'Projectile collision channel is already assigned differently.'}
$backup=Join-Path $targetRoot ('Saved/CombatReuseBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
if(!$existingChannels.Count){
    $configBackup=Join-Path $backup 'Config/DefaultEngine.ini'
    New-Item -ItemType Directory -Path (Split-Path $configBackup) -Force | Out-Null
    Copy-Item -LiteralPath $engineConfig -Destination $configBackup
    Add-Content -LiteralPath $engineConfig -Value ("`n[/Script/Engine.CollisionProfile]`n"+$collisionLine)
}
foreach($job in $changed){
 if(Test-Path -LiteralPath $job.target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null;Copy-Item -LiteralPath $job.target -Destination $saved}
}
foreach($job in $changed){
 New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
 Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 if((Get-FileHash -LiteralPath $job.target).Hash -ne $job.sha256){throw 'Installed hash differs'}
}
$obsoleteRelative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/Public/CelestPhysicalSkillDamage.h'
$obsolete=[IO.Path]::GetFullPath((Join-Path $targetRoot $obsoleteRelative))
if(!$obsolete.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Obsolete target outside project'}
if(!(Test-Path (Join-Path $repoRoot ('unreal/'+$obsoleteRelative))) -and (Test-Path -LiteralPath $obsolete)){
 $saved=Join-Path $backup $obsoleteRelative
 New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null
 Copy-Item -LiteralPath $obsolete -Destination $saved
 Remove-Item -LiteralPath $obsolete
}
$gameConfig=Join-Path $targetRoot 'Config/DefaultGame.ini'
$gameText=if(Test-Path -LiteralPath $gameConfig){Get-Content -LiteralPath $gameConfig -Raw}else{''}
$cookLines=@('+DirectoriesToAlwaysCook=(Path="/Game/Creatures/Summoning")', '+DirectoriesToAlwaysCook=(Path="/Game/Combat/VFX/IceVines")', '+DirectoriesToAlwaysCook=(Path="/Game/Combat/VFX/HealerIce")', '+DirectoriesToAlwaysCook=(Path="/Game/Combat/VFX/HealerSkills")')
$cookLines+='+DirectoriesToAlwaysCook=(Path="/Game/Combat/VFX/DruidSkills")'
$cookLines+='+DirectoriesToAlwaysCook=(Path="/Game/Combat/VFX/LightmageSkills")'
$cookLines+='+DirectoriesToAlwaysCook=(Path="/Game/Combat/Projectiles/Arrow/SkillEffects")'
if ((Test-Path -LiteralPath (Join-Path $targetRoot 'Content/_SplineVFX/_GenericSource/BP/BP_SplineVFX_Holy.uasset')) -or
    (Test-Path -LiteralPath (Join-Path $targetRoot 'Content/_SplineVFX/NS/NS_Spline_EnergyLoop.uasset'))) {
 $cookLines+='+DirectoriesToAlwaysCook=(Path="/Game/_SplineVFX")'
}
$missingCookLines=@($cookLines | Where-Object { !$gameText.Contains($_) })
if($missingCookLines.Count){
 if(Test-Path -LiteralPath $gameConfig){$saved=Join-Path $backup 'Config/DefaultGame.ini';New-Item -ItemType Directory -Path (Split-Path $saved) -Force |Out-Null;Copy-Item -LiteralPath $gameConfig -Destination $saved}
 Add-Content -LiteralPath $gameConfig -Value ("`n[/Script/UnrealEd.ProjectPackagingSettings]`n"+($missingCookLines -join "`n"))
}
@{backup=$backup;files=$changed;retiredHeader=$obsoleteRelative;installedAtUtc=[DateTime]::UtcNow.ToString('o')} | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $repoRoot 'tmp/combat-reuse-installed.json') -Encoding utf8
Write-Output ('Verified '+$changed.Count+' installed files. Backup: '+$backup)
