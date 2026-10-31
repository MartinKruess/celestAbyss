param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$log=Join-Path $repoRoot 'tmp/targeting-native.log'
$tests=@('Celest.Targeting.Approach','Celest.CombatRange.Surface')
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') ('-ExecCmds=Automation RunTests '+($tests -join '+')) '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/targeting-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Targeting test process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}'){throw 'Targeting assertion failure'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing passed test: $test"}}
Write-Output 'Target acquisition, approach cancellation, arrival, toolbar double-click and surface-range checks passed.'
