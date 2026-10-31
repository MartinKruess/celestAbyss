param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$log=Join-Path $repoRoot 'tmp/dev-map-native.log'
$tests=@('Celest.Healing.Visuals','Celest.Healing.Execution','Celest.Debuffs.Targets','Celest.BuffStrip.Display','Celest.Toolbar.Swapping','Celest.ShieldSkills.Execution','Celest.DevMap.CombatFixtures','Celest.Hunter.Effects','Celest.Targeting.Approach','Celest.CombatRange.Surface','Celest.Combat.Core','Celest.AutoAttack.Timing','Celest.MovingTarget.Core','Celest.DamageNumbers.Targets','Celest.Death.Creature','Celest.ProjectileSkills.Execution','Celest.Arrow.Execution','Celest.FrontendApi.CharacterStats','Celest.InventorySlice.Core','Celest.ItemIcons.AssignedAssets')
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') ('-ExecCmds=Automation RunTests '+($tests -join '+')) "-CelestHealingFixtures=$repoRoot/tmp/healing-runtime-fixtures.json" "-CelestDebuffFixtures=$repoRoot/tmp/debuff-runtime-fixtures.json" "-CelestShieldFixtures=$repoRoot/tmp/shield-runtime-fixtures.json" "-CelestHunterFixtures=$repoRoot/tmp/hunter-runtime-fixtures.json" "-CelestHunterEffectsFixtures=$repoRoot/tmp/hunter-effect-fixtures.json" '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/dev-map-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Dev map native process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}|Fatal error'){throw 'Dev map native regression failure'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing test: $test"}}
Write-Output 'Twenty native groups including healing, shared debuffs, buff UI and shield skills passed.'

