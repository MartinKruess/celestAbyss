param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
Push-Location $repoRoot
try { & node scripts/buildHunterRuntimeFixtures.js; if($LASTEXITCODE -ne 0){throw 'Fixture generation failed'} } finally { Pop-Location }
$tests=@('Celest.AutoAttack.Melee','Celest.AutoAttack.Timing','Celest.Combat.Core','Celest.CombatRange.Surface','Celest.Targeting.Approach','Celest.Hunter.Effects','Celest.Arrow.Execution','Celest.ProjectileSkills.Execution','Celest.FrontendApi.CharacterStats','Celest.Death.Creature','Celest.ShieldSkills.Execution')
$log=Join-Path $repoRoot 'tmp/melee-auto-native.log'
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') ('-ExecCmds=Automation RunTests '+($tests -join '+')) "-CelestHunterFixtures=$repoRoot/tmp/hunter-runtime-fixtures.json" "-CelestHunterEffectsFixtures=$repoRoot/tmp/hunter-effect-fixtures.json" "-CelestShieldFixtures=$repoRoot/tmp/shield-runtime-fixtures.json" '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/melee-auto-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Melee autoattack test process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}'){throw 'Melee autoattack regression failed'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing passed test: $test"}}
Write-Output 'Melee autoattack, real delayed 100/90 hits, interruptions and existing combat regressions passed.'
