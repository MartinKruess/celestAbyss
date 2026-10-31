param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
$running=@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -and $_.CommandLine.Replace('/','\') -like "*$targetRoot*"})
if($running.Count){throw 'Close the saved project editor and server before installation.'}
$log=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/death-native.log') -Raw
foreach($test in @('Celest.Arrow.Execution','Celest.Death.Creature','Celest.Death.Persistence','Celest.Death.State','Celest.FrontendApi.PlayContract','Celest.FrontendApi.ServerLogout','Celest.BodyBuff.Visual','Celest.BodyBuff.Activation','Celest.MovementBuff.Execution','Celest.MovementBuff.Visual','Celest.BuffCatalog.Execution')){
 if($log -notmatch ('Test Completed. Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing successful test: $test"}
}
if($log -match 'Test Completed. Result=\{Fail\}'){throw 'Failed native tests'}
$backend=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/death-backend-targeted.log') -Raw
if($backend -notmatch 'pass 33' -or $backend -notmatch 'fail 0'){throw 'Backend regression checks must pass'}
$jobs=@()
foreach($relative in @('Public/CelestPlayTypes.h','Public/CelestPlayerState.h','Public/CelestCharacter.h','Public/CelestPlayerController.h','Public/CelestGameMode.h','Public/CelestCreature.h','Public/CelestDeathScreen.h','Public/CelestBreathingEditorLibrary.h',
 'Private/CelestPlayProtocol.cpp','Private/CelestPlayerState.cpp','Private/CelestPlayerDeath.cpp','Private/CelestCharacter.cpp','Private/CelestCharacterDeath.cpp','Private/CelestPlayerController.cpp','Private/CelestDeathController.cpp','Private/CelestDeathScreen.cpp','Private/CelestGameMode.cpp','Private/CelestRespawn.cpp','Private/CelestCreature.cpp','Private/CelestBreathingEditorLibrary.cpp','Private/Tests/CelestDeathTests.cpp')){
 $path='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$relative
 $jobs+=@{source=(Join-Path $PSScriptRoot $path);relative=$path}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/Binaries/Win64/$name");relative="Plugins/CelestFrontendApi/Binaries/Win64/$name"}
}
foreach($job in $jobs){
 if(!(Test-Path -LiteralPath $job.source)){throw "Missing source: $($job.source)"}
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid installation path'}
}
$backupRoot=Join-Path $targetRoot ('Saved/DeathSystemBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 $hash=(Get-FileHash -LiteralPath $job.source).Hash
 if(!(Test-Path -LiteralPath $job.target) -or (Get-FileHash -LiteralPath $job.target).Hash -ne $hash){
  if(Test-Path -LiteralPath $job.target){
   $backup=Join-Path $backupRoot $job.relative
   New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null
   Copy-Item -LiteralPath $job.target -Destination $backup
  }
  New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
  Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 }
 if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw "Installation mismatch: $($job.relative)"}
 $files+=@{path=$job.target;sha256=$hash}
}
@{files=$files;backup=$backupRoot;nativeTestGroups=11;backendTests=33;animation='/Game/Combat/Animations/Wizard/A_Herby_DieAnim'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $repoRoot 'tmp/death-installed.json')
Write-Output "Death system installed; $($files.Count) files verified and previous versions backed up."
