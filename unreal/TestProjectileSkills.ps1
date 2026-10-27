param([string]$EngineRoot='E:\Unreal_Engine_5.8\UE_5.8')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$log=Join-Path $root 'tmp\projectile-skills-native.log'
& (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost\FrontendApiHost.uproject') '-ExecCmds=Automation RunTests Celest.ProjectileSkills' '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $root 'tmp\projectile-skills-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Projectile skill test process failed.'}
$results=Get-Content -LiteralPath $log
if(@($results|Select-String 'Test Completed. Result=\{Success\}.*Celest.ProjectileSkills.Execution').Count -ne 1 -or @($results|Select-String 'Test Completed. Result=\{Fail\}').Count){throw 'Projectile skill assertions failed or result missing.'}
Write-Output 'Projectile skills passed: authoritative learned hotbar binding, cast cancellation, release mana recheck/payment, independent cooldowns, damage on impact exactly once, twelve-centimetre mesh, eight-metre speed and class palettes.'
