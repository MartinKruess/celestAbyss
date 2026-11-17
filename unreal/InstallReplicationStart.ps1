param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
$running=@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe' OR Name = 'UnrealEditor-Cmd.exe'" | Where-Object {$_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($targetRoot)})
if($running.Count){throw 'Save and close editor and dedicated before installing'}
$testLog=Get-Item (Join-Path $repoRoot 'tmp/replication-start-fix-native.log')
$text=Get-Content -LiteralPath $testLog.FullName -Raw
if($text -match 'Result=\{Fail\}' -or $text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Skills.PhysicalArea\}'){throw 'Successful native tests required'}
if($text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Skills.ExtendedPhysicalArea\}'){throw 'Successful extended area tests required'}
if($text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Skills.Breakthrough\}'){throw 'Successful two-phase breakthrough test required'}
$sources=@('Public/CelestSkills.h','Public/CelestPlayerState.h','Public/CelestCharacter.h','Public/CelestPassiveMechanics.h','Private/CelestPermanentPassives.cpp','Private/CelestPlayerState.cpp','Private/CelestPlayerDeath.cpp','Private/CelestPlayProtocol.cpp','Private/CelestProjectileSkills.cpp','Private/CelestArrowAttacks.cpp','Private/CelestHealingSkills.cpp','Private/CelestMovementBuff.cpp','Private/CelestSkillTooltipWidget.cpp','Private/Tests/CelestPermanentPassivesTests.cpp')
$sources+=@('Private/CelestBreakthrough.cpp','Private/Tests/CelestBreakthroughTests.cpp')
$sources+=@('Public/CelestBatchArea.h','Private/CelestBatchArea.cpp','Private/Tests/CelestBatchAreaTests.cpp','Private/CelestPlayerDebuffs.cpp')
if($text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Skills.BatchArea\}'){throw 'Successful batch area test required'}
$sources+=@('Public/CelestDamageNumbers.h','Private/CelestDamageNumbers.cpp')
$sources+=@('Private/CelestTriggeredPassives.cpp','Private/CelestMeleeAutoAttack.cpp','Private/CelestCharacter.cpp','Private/Tests/CelestTriggeredPassivesTests.cpp')

$sources+=@('Public/CelestDebuffs.h','Public/CelestCombatHit.h','Public/CelestMagicProjectile.h','Public/CelestArrowProjectile.h','Private/CelestTargetPassives.cpp','Private/CelestDebuffs.cpp','Private/CelestCreature.cpp','Private/CelestCreatureDebuffs.cpp','Private/CelestPlayerDebuffs.cpp','Private/CelestMagicProjectile.cpp','Private/CelestArrowProjectile.cpp','Private/CelestHunterEffects.cpp','Private/Tests/CelestTargetPassivesTests.cpp')
$sources+=@('Public/CelestSingleHitEffects.h','Public/CelestCreature.h','Private/CelestTrainingTarget.cpp','Private/Tests/CelestSingleHitEffectsTests.cpp')
$sources+=@('Public/CelestCombatDamage.h','Private/CelestKunai.cpp','Private/CelestDamageReplay.cpp','Private/Tests/CelestSpecialMechanicsTests.cpp')
$sources+=@('Public/CelestSkillModifiers.h','Private/CelestSkillModifiers.cpp','Private/CelestStatusAttack.cpp','Private/CelestItemSlotWidget.cpp','Private/Tests/CelestCatalogModifierTests.cpp')
$sources+=@('Private/CelestCombatProtection.cpp','Private/CelestReactiveCombat.cpp','Private/CelestCombatToggles.cpp','Private/CelestBuffStrip.cpp','Private/Tests/CelestRemainingMechanicsTests.cpp','Private/Tests/CelestBuffCatalogTests.cpp')
$sources+=@('Public/CelestPlayTypes.h','Public/CelestDevMonster.h','Public/CelestSkillsWidget.h','Public/CelestPlayerController.h','Private/CelestRemainingCombat.cpp','Private/CelestThreat.cpp','Private/CelestDevMonster.cpp','Private/CelestForgottenSpell.cpp','Private/CelestPlayerController.cpp','Private/CelestSkillsWidget.cpp','Private/CelestSkillNodeWidget.cpp','Private/Tests/CelestRemainingMechanicsTests.cpp','Private/Tests/CelestBuffCatalogTests.cpp')
$sources+=@('Private/CelestDash.cpp','Private/CelestCharacterDeath.cpp','Private/Tests/CelestDashTests.cpp')
$sources+=@('Public/CelestDamageTestZone.h','Private/CelestStealth.cpp','Private/CelestShadowCharge.cpp','Private/Tests/CelestStealthTests.cpp')
$sources+=@('Private/CelestBoundShot.cpp','Private/Tests/CelestBoundShotTests.cpp')
$sources+=@('Private/CelestKnockback.cpp','Private/Tests/CelestExtendedPhysicalAreaTests.cpp','Public/CelestPhysicalArea.h','Private/CelestPhysicalArea.cpp','Private/CelestAttackSkillPassives.cpp','Private/Tests/CelestPhysicalAreaTests.cpp')
$sources+=@('Private/CelestDeadlyDance.cpp','Private/CelestShieldSkills.cpp','Private/Tests/CelestDanceRockTests.cpp')
if($text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Skills.DanceRock\}'){throw 'Dance and Rock native test required'}
$sources+=@('Public/CelestPhysicalSkillDamage.h','Private/CelestAreaHitSequence.cpp','Private/Tests/CelestRogueAreaTests.cpp')
if($text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Skills.RogueArea\}'){throw 'Rogue area native test required'}
$sources+=@('Private/Tests/CelestDebuffTests.cpp')
$sources=@($sources | Select-Object -Unique)
$jobs=@()
foreach($source in $sources){$relative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$source;$jobs+=@{source=(Join-Path $PSScriptRoot $relative);relative=$relative}}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}}
$jobs+=@{source=(Join-Path $PSScriptRoot 'FrontendApiHost/Content/Combat/Animations/Prototypes/A_BoundShot_Roll_InPlace.uasset');relative='Content/Combat/Animations/Prototypes/A_BoundShot_Roll_InPlace.uasset'}
foreach($job in $jobs){
 if(!(Test-Path -LiteralPath $job.source)){throw ('Source missing: '+$job.source)}
 if((Get-Item -LiteralPath $job.source).LastWriteTimeUtc -gt $testLog.LastWriteTimeUtc){throw ('Source changed after tests: '+$job.source)}
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target outside project'}
}
$backup=Join-Path $targetRoot ('Saved/ReplicationStartFixBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 if(Test-Path -LiteralPath $job.target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null;Copy-Item -LiteralPath $job.target -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null;Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 $hash=(Get-FileHash -LiteralPath $job.source).Hash;if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw 'Installed hash differs'}
 $files+=@{path=$job.target;sha256=$hash}
}
@{backup=$backup;files=$files;installedAtUtc=[DateTime]::UtcNow.ToString('o');personalReview='pending'} | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $repoRoot 'tmp/replication-start-fix-installed.json') -Encoding utf8
Write-Output "Replication start fix installed; backup: $backup"
