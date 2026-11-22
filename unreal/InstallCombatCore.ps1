param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
$running=@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($targetRoot)})
if($running.Count){throw 'Save and close editor and dedicated before installing'}
$skillManifest=Get-Content (Join-Path $repoRoot 'data/skills.manifest.json') -Raw | ConvertFrom-Json
if($skillManifest.pendingDatabaseUpdates){throw 'Apply scripts/applyAncestorTargetFollowing.mjs --apply and exportSkillCatalog.js before installing the staged ancestor change'}
$log=Get-Content (Join-Path $repoRoot 'tmp/dev-map-native.log') -Raw
foreach($test in @('Celest.Healing.Visuals','Celest.Healing.Execution','Celest.Debuffs.Targets','Celest.BuffStrip.Display','Celest.Toolbar.Swapping','Celest.ShieldSkills.Execution','Celest.DevMap.CombatFixtures','Celest.ItemIcons.AssignedAssets','Celest.Hunter.Effects','Celest.Targeting.Approach','Celest.CombatRange.Surface','Celest.Combat.Core','Celest.AutoAttack.Timing','Celest.MovingTarget.Core','Celest.DamageNumbers.Targets','Celest.Death.Creature','Celest.ProjectileSkills.Execution','Celest.Arrow.Execution','Celest.FrontendApi.CharacterStats','Celest.InventorySlice.Core')){
 if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing passed test: $test"}
}
if($log -match 'Result=\{Fail\}'){throw 'Native test failure'}
$dragChecks=Get-Content (Join-Path $repoRoot 'tmp/drag-preview-native-final.log') -Raw
if($dragChecks -match 'Result=\{Fail\}|Fatal error'){throw 'Drag preview regression failure'}
foreach($test in @('Celest.ProjectileSkills.Execution','Celest.ItemIcons.AssignedAssets','Celest.Hunter.Effects')){
 if($dragChecks -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing drag regression: $test"}
}
$backend=Get-Content (Join-Path $repoRoot 'tmp/dev-map-backend-final.log') -Raw
if($backend -notmatch 'pass 79' -or $backend -notmatch 'fail 0'){throw 'Dev-map, inventory, shield and combat backend tests must pass'}
$tested=Get-Content (Join-Path $repoRoot 'tmp/dev-map-tested-artifact.json') -Raw | ConvertFrom-Json
$binaryHash=(Get-FileHash (Join-Path $PSScriptRoot 'FrontendApiHost/Binaries/Win64/UnrealEditor-CelestFrontendApi.dll')).Hash
$nativeHash=(Get-FileHash (Join-Path $repoRoot 'tmp/dev-map-native.log')).Hash
$backendHash=(Get-FileHash (Join-Path $repoRoot 'tmp/dev-map-backend-final.log')).Hash
if($binaryHash -ne $tested.dllSha256 -or $nativeHash -ne $tested.nativeLogSha256 -or $backendHash -ne $tested.backendLogSha256){throw 'Tests do not match the staged artifact'}
if(@($tested.shieldAnimations).Count -ne 5){throw 'Five tested shield animation hashes required'}
foreach($animation in $tested.shieldAnimations){
 if($animation.name -notmatch '^A_Shield(Strike|Storm)(_Run|_Start|_Finish)?_Quinn$'){throw 'Unexpected shield asset name'}
 $asset=Join-Path $PSScriptRoot ('FrontendApiHost/Content/Combat/Animations/Shield/'+$animation.name+'.uasset')
 if((Get-FileHash -LiteralPath $asset).Hash -ne $animation.sha256){throw 'Shield animation changed after testing'}
}
$sources=@('Private/CelestHealingSkills.cpp','Private/Tests/CelestHealingTests.cpp','Public/CelestDebuffs.h','Private/CelestDebuffs.cpp','Private/CelestPlayerDebuffs.cpp','Private/CelestPlayerDeath.cpp','Private/CelestCharacter.cpp','Private/CelestBuffStrip.cpp','Private/CelestCharacterWidget.cpp','Private/Tests/CelestDebuffTests.cpp','Public/CelestSkills.h','Public/CelestCharacter.h','Public/CelestCombatDamage.h','Public/CelestCombatHit.h','Public/CelestDamageNumbers.h','Public/CelestCreature.h','Public/CelestArrowProjectile.h','Public/CelestMagicProjectile.h',
 'Public/CelestTargeting.h','Public/CelestItemSlotWidget.h','Private/CelestTargeting.cpp','Private/CelestCombatEscapeInput.cpp','Private/CelestPlayerController.cpp','Private/CelestItemSlotWidget.cpp','Private/Tests/CelestTargetingTests.cpp',
 'Public/CelestPlayerState.h','Public/CelestPlayerController.h','Private/CelestPlayerState.cpp','Private/CelestDamageNumbers.cpp','Private/Tests/CelestStatsTests.cpp',
 'Private/CelestCreature.cpp','Private/CelestTrainingTarget.cpp','Private/CelestMagicProjectile.cpp','Private/CelestArrowProjectile.cpp','Private/CelestProjectileSkills.cpp','Private/CelestArrowAttacks.cpp','Private/CelestPlayProtocol.cpp','Private/Tests/CelestCombatCoreTests.cpp','Private/Tests/CelestProjectileSkillTests.cpp',
 'Public/CelestAncestorVisual.h','Private/CelestAncestorVisual.cpp','Private/CelestHunterEffects.cpp','Private/CelestCreatureDebuffs.cpp','Private/CelestMovementBuff.cpp','Public/CelestTargetWidget.h','Private/CelestTargetWidget.cpp','Private/Tests/CelestHunterEffectsTests.cpp',
 'Private/CelestDragPreview.h','Private/CelestSkillNodeWidget.cpp','Private/CelestItemTooltip.h','Private/CelestLootPolicy.h','Private/CelestInventoryActions.cpp','Private/CelestShieldSkills.cpp','Private/Tests/CelestShieldSkillsTests.cpp','Private/CelestToolbarSkills.cpp','Private/Tests/CelestToolbarSwapTests.cpp',
 'Public/CelestGameMode.h','Private/CelestGameMode.cpp','Public/CelestInventoryTypes.h','Private/CelestInventoryTypes.cpp','Private/CelestInventoryProtocol.cpp','Private/CelestInventoryController.cpp','Private/CelestPickupPromptWidget.cpp','Private/Tests/CelestInventorySliceTests.cpp',
 'Public/CelestDpsMeter.h','Public/CelestDevMonster.h','Private/CelestDevMonster.cpp','Private/CelestDevMapConfig.inl','Private/CelestDevMap.cpp','Public/CelestTrainingTarget.h',
 'Public/CelestMerchant.h','Private/CelestMerchant.cpp','Public/CelestMerchantWidget.h','Private/CelestMerchantWidget.cpp','Private/CelestMerchantInteraction.cpp','Private/Tests/CelestDevMapTests.cpp')
$sources+=@('Private/CelestCharacterDeath.cpp','Public/CelestHealingVisual.h','Private/CelestHealingVisual.cpp','Private/Tests/CelestHealingVisualTests.cpp')
$jobs=@()
foreach($source in $sources){$relative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$source;$jobs+=@{source=(Join-Path $PSScriptRoot $relative);relative=$relative}}
$healingMaterial=Join-Path $PSScriptRoot 'FrontendApiHost/Content/Combat/Healing/Drafts/M_HealingVeil.uasset'
if((Get-FileHash -LiteralPath $healingMaterial).Hash -ne $tested.healingMaterialSha256){throw 'Healing material changed after testing'}
$jobs+=@{source=$healingMaterial;relative='Content/Combat/Healing/Drafts/M_HealingVeil.uasset'}
$healingSpark=Join-Path $PSScriptRoot 'FrontendApiHost/Content/Combat/Healing/Drafts/M_HealingSpark.uasset'
if((Get-FileHash -LiteralPath $healingSpark).Hash -ne $tested.healingSparkSha256){throw 'Healing sparkle material changed after testing'}
$jobs+=@{source=$healingSpark;relative='Content/Combat/Healing/Drafts/M_HealingSpark.uasset'}
foreach($material in @('M_HealingFog_Draft','M_HealingCross_Draft')){
 $source=Join-Path $PSScriptRoot ('FrontendApiHost/Content/Combat/Healing/Drafts/'+$material+'.uasset')
 $expected=$tested.healingApprovedMaterials | Where-Object { $_.name -eq $material }
 if(!$expected -or (Get-FileHash -LiteralPath $source).Hash -ne $expected.sha256){throw 'Approved healing material changed after testing'}
 $jobs+=@{source=$source;relative=('Content/Combat/Healing/Drafts/'+$material+'.uasset')}
}
$jobs+=@{source=(Join-Path $PSScriptRoot 'FrontendApiHost/Content/Combat/Materials/M_HunterAstralPrototype.uasset');relative='Content/Combat/Materials/M_HunterAstralPrototype.uasset'}
foreach($name in @('A_Knight_094_Schildstoss_Quinn','A_ShieldStorm_Quinn','A_ShieldStorm_Run_Quinn','A_ShieldStorm_Start_Quinn','A_ShieldStorm_Finish_Quinn')){
 $relative='Content/Combat/Animations/Shield/'+$name+'.uasset'
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$relative));relative=$relative}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}
}
foreach($job in $jobs){
 if(!(Test-Path -LiteralPath $job.source)){throw 'Source missing'}
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target outside project'}
}
$backup=Join-Path $targetRoot ('Saved/CombatCoreBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 if(Test-Path -LiteralPath $job.target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null;Copy-Item -LiteralPath $job.target -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
 Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 $hash=(Get-FileHash -LiteralPath $job.source).Hash
 if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw 'Installed hash differs'}
 $files+=@{path=$job.target;sha256=$hash}
}
@{backup=$backup;files=$files;installedAtUtc=[DateTime]::UtcNow.ToString('o');personalReview='pending'} | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $repoRoot 'tmp/combat-core-installed.json') -Encoding utf8
Write-Output "Shared combat installed; backup: $backup"

