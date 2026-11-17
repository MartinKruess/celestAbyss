param([string]$EngineRoot='E:\Unreal_Engine_5.8\UE_5.8')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$log=Join-Path $root 'tmp\moving-target-native.log'
& (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost\FrontendApiHost.uproject') '-ExecCmds=Automation RunTests Celest.MovingTarget' '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $root 'tmp\moving-target-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Moving target native test process failed.'}
$results=Get-Content -LiteralPath $log
if(@($results|Select-String 'Test Completed. Result=\{Success\}.*Celest.MovingTarget.Core').Count -ne 1 -or @($results|Select-String 'Test Completed. Result=\{Fail\}').Count){throw 'Moving target assertions failed or result missing.'}
Write-Output 'Moving target fixture and pursuit passed: replicated two-metre slide after release, repeated-shot guard/reset, optional side step, homing past the old aimpoint, lateral tracking and finite 150-percent total travel budget. Actual projectile collision remains an interactive check.'
