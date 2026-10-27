param([string]$EngineRoot='E:\Unreal_Engine_5.8\UE_5.8')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$log=Join-Path $root 'tmp\inventory-slice-native.log'
& (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost\FrontendApiHost.uproject') '-ExecCmds=Automation RunTests Celest.InventorySlice' '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $root 'tmp\inventory-slice-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Inventory slice native test process failed.'}
$results=Get-Content -LiteralPath $log
if(@($results|Select-String 'Test Completed. Result=\{Success\}.*Celest.InventorySlice.Core').Count -ne 1 -or @($results|Select-String 'Test Completed. Result=\{Fail\}').Count){throw 'Inventory slice assertions failed or test result missing.'}
Write-Output 'Inventory slice passed: stacks, storage/gold roundtrip, atomic capacity failure, single death, XP/SP, authoritative potion use, duplicate actions, cooldown, storage access denial, complete 600/250/260 world-bundle pickup sequence, duplicate/foreign pickup rejection, intact bundle on insufficient capacity, competing item/gold deposit and withdrawal revisions, and atomic full-storage/full-inventory transfer rejection.'
