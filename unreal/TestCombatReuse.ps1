param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8',[string]$Project='')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'FrontendRelease.ps1')
$testedBuild=Assert-FrontendBuild
$repoRoot=Split-Path $PSScriptRoot
Push-Location $repoRoot
try {foreach($script in @('buildBuffRuntimeFixtures','buildSkillLearningFixtures','buildHealingRuntimeFixtures','buildDebuffRuntimeFixtures','buildHunterRuntimeFixtures')){& node ('scripts/'+$script+'.js');if($LASTEXITCODE -ne 0){throw ('Fixture generation failed: '+$script)}}} finally {Pop-Location}
if(!$Project){$Project=Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject'}
$tests=@('Celest.InventorySlice.Core','Celest.Companions.PortalSummon','Celest.Weapons.TransitionZones','Celest.Animation.WeaponTransitionLocomotion','Celest.SkillQuests.Completion','Celest.Combat.AuditFixes','Celest.Targeting.Approach','Celest.Skills.SoulCollection','Celest.Hunter.SmoothFacing','Celest.Healing.Visuals','Celest.Combat.Reuse','Celest.Skills.BatchArea','Celest.Skills.Breakthrough','Celest.ShieldSkills.Execution','Celest.AutoAttack.Crossbow','Celest.Skills.RogueArea','Celest.Skills.RoguePresentation','Celest.Skills.RogueTiming','Celest.Skills.DanceRock','Celest.Skills.ExtendedPhysicalArea','Celest.Skills.PhysicalArea','Celest.Skills.BoundShot','Celest.Skills.IceVines.Visual','Celest.Skills.Stealth','Celest.Skills.GoodReflexesDash','Celest.DevMap.CombatFixtures','Celest.Skills.RemainingMechanics','Celest.Skills.DefinedCombat','Celest.Skills.CatalogModifiers','Celest.Skills.SpecialMechanics','Celest.BuffCatalog.Execution','Celest.Skills.SingleHitEffects','Celest.Skills.TargetPassives','Celest.Skills.AttackTriggeredPassives','Celest.AutoAttack.Melee','Celest.AutoAttack.Timing','Celest.Skills.PermanentPassives','Celest.Skills.AttackPassives','Celest.Skills.FractionalPrerequisites','Celest.ProjectileSkills.Execution','Celest.Arrow.Execution','Celest.Hunter.Effects','Celest.Healing.Execution','Celest.Debuffs.Targets','Celest.Combat.Core','Celest.FrontendApi.PlayContract','Celest.FrontendApi.CharacterStats','Celest.FrontendApi.SkillTooltip')
$tests+='Celest.BuffStrip.Display'
$tests+='Celest.GameMenu.Layout'
$tests+='Celest.Skills.LuminosFlight'
$log=Join-Path $repoRoot 'tmp/combat-reuse-native.log'
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') $Project ('-ExecCmds=Automation RunTests '+($tests -join '+')) "-CelestBuffFixtures=$repoRoot/tmp/batch-buff-runtime-fixtures.json" "-CelestLearningFixtures=$repoRoot/tmp/skill-learning-fixtures.json" "-CelestHealingFixtures=$repoRoot/tmp/healing-runtime-fixtures.json" "-CelestDebuffFixtures=$repoRoot/tmp/debuff-runtime-fixtures.json" "-CelestShieldFixtures=$repoRoot/tmp/shield-runtime-fixtures.json" "-CelestHunterFixtures=$repoRoot/tmp/hunter-runtime-fixtures.json" "-CelestHunterEffectsFixtures=$repoRoot/tmp/hunter-effect-fixtures.json" '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/combat-reuse-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Native combat reuse process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}'){throw 'Combat reuse regression failed'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw ('Missing success: '+$test)}}
Write-Output ('All '+$tests.Count+' native combat reuse regression groups passed.')


Write-FrontendTestProof 'combat' $testedBuild
