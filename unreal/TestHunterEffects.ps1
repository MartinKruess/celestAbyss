param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$log=Join-Path $repoRoot 'tmp/hunter-effects-native.log'
$tests=@('Celest.Hunter.Effects','Celest.Targeting.Approach','Celest.CombatRange.Surface','Celest.Combat.Core','Celest.AutoAttack.Timing','Celest.MovingTarget.Core','Celest.DamageNumbers.Targets','Celest.Death.Creature','Celest.ProjectileSkills.Execution','Celest.Arrow.Execution','Celest.FrontendApi.CharacterStats','Celest.InventorySlice.Core')
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') ('-ExecCmds=Automation RunTests '+($tests -join '+')) "-CelestHunterFixtures=$repoRoot/tmp/hunter-runtime-fixtures.json" "-CelestHunterEffectsFixtures=$repoRoot/tmp/hunter-effect-fixtures.json" '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/hunter-effects-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Hunter effects process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}' -or $text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Hunter.Effects\}'){throw 'Hunter effects failed or missing'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing regression: $test"}}
Write-Output 'Hunter distribution, poison refresh/ticks, ancestors, critical, control and preview checks passed.'
