param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$log=Join-Path $repoRoot 'tmp/level-up-native.log'
Push-Location $repoRoot
try { & node scripts/buildHealingRuntimeFixtures.js; if($LASTEXITCODE -ne 0){throw 'Healing fixture generation failed'} } finally { Pop-Location }
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') '-ExecCmds=Automation RunTests Celest.LevelUp+Celest.FrontendApi.CharacterStats+Celest.Healing+Celest.Inventory' ('-CelestHealingFixtures='+ (Join-Path $repoRoot 'tmp/healing-runtime-fixtures.json')) '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/level-up-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Level-up test process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}'){throw 'Native regression failure'}
if($text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.LevelUp.Threshold\}') {throw 'Missing level-up test result'}
Write-Output 'Level-up threshold, XP integration and selected regressions passed.'
