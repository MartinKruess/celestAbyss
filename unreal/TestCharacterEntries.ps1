param([string]$Characters='D:/Projects/celestAbyss/tmp/rejoin-class-characters.json',[switch]$NetworkEmulation,[string]$AccountFile='E:/CelestAbyss_UE/CelestAbyss/Saved/Local/TestAccount.json')
$ErrorActionPreference='Stop'
$project='E:/CelestAbyss_UE/CelestAbyss/CelestAbyss.uproject'
$editor='E:/Unreal_Engine_5.8/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe'
$repoRoot=Split-Path $PSScriptRoot
if(@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -match 'CelestAbyss.uproject' -and $_.CommandLine -notmatch '-server'}).Count){throw 'Existing editor must be closed'}
$env:CELEST_DEV_ACCOUNT_FILE=$AccountFile
$env:CELEST_ENTRY_CHARACTERS=$Characters
$env:CELEST_ENTRY_IMPAIRED=if($NetworkEmulation){'1'}else{'0'}
$reportName=if($NetworkEmulation){'all-classes-impaired-entries'}else{'all-classes-live-entries'}
$env:CELEST_ENTRY_REPORT=Join-Path $repoRoot ('tmp/'+$reportName+'.json')
$script=(Join-Path $PSScriptRoot 'ReviewCharacterEntries.py').Replace('\','/')
$log=(Join-Path $repoRoot ('tmp/'+$reportName+'.log')).Replace('\','/')
$process=Start-Process -FilePath $editor -ArgumentList @(('"'+$project+'"'),'/Game/Frontend/L_Frontend',('-ExecCmds="py '+$script+'"'),('-abslog="'+$log+'"'),'-nosound','-nosplash','-unattended') -WindowStyle Hidden -PassThru
$process.WaitForExit()
if($process.ExitCode -ne 0){throw 'Character entry editor failed'}
$results=Get-Content $env:CELEST_ENTRY_REPORT -Raw | ConvertFrom-Json
$results=@($results)
$expected=Get-Content $Characters -Raw | ConvertFrom-Json
$expected=@($expected)
if($results.Count -ne $expected.Count -or @($results | Where-Object {$_.success -ne $true}).Count -or (@($results.name | Sort-Object -Unique).Count -ne $expected.Count)){throw 'At least one character entry failed'}
Write-Output ('Normal login and complete dedicated entry succeeded for '+$results.Count+' characters.')
