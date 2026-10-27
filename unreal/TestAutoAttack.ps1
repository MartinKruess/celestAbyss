param([string]$EngineRoot='E:\Unreal_Engine_5.8\UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$log=Join-Path $repoRoot 'tmp\auto-attack-tests.log'
& (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost\FrontendApiHost.uproject') '-ExecCmds=Automation RunTests Celest.AutoAttack' '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp\auto-attack-tests.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Auto-attack native test process failed.'}
$results=Get-Content -LiteralPath $log
if(@($results|Select-String 'Test Completed. Result=\{Success\}.*Celest.AutoAttack.Timing').Count -ne 1 -or @($results|Select-String 'Test Completed. Result=\{Fail\}').Count){throw 'Auto-attack assertions failed or result missing.'}
Write-Output 'Auto-attack timing passed: 1.1 attacks/second, skill suspension plus 0.5 seconds recovery, retained attack cadence, 10m range and 11m/s projectile with finite 15m pursuit.'
