param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$log=Join-Path $repoRoot 'tmp/combat-core-native.log'
$tests=@('Celest.Combat.Core','Celest.AutoAttack.Timing','Celest.MovingTarget.Core')
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') ('-ExecCmds=Automation RunTests '+($tests -join '+')) '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/combat-core-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Combat core test process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}'){throw 'Combat core test failure'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing passed test: $test"}}
Write-Output 'Shared physical/magical combat, boss modifiers and timing/moving-target checks passed.'
