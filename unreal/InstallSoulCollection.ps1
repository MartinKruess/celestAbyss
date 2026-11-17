param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$target=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $target 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
$log=Get-Content -LiteralPath (Join-Path $repo 'tmp/soul-native-final.log') -Raw
foreach($name in @('Celest.Skills.SoulCollection','Celest.Skills.Stealth','Celest.Debuffs.Targets','Celest.AutoAttack.Crossbow','Celest.Arrow.Execution','Celest.SkillIcons.AssignedAssets')){
 if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')){throw "Missing native success: $name"}
}
if($log -match 'Result=\{Fail\}'){throw 'Native test failure'}
$running=Get-CimInstance Win32_Process | Where-Object {$_.Name -in @('UnrealEditor.exe','UnrealEditor-Cmd.exe') -and $_.CommandLine -like ('*'+$target+'*')}
if($running){throw 'Close this project editor and Dedicated before installation'}
$backup=Join-Path $target ('Saved/SoulCollectionBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
$sourceFiles=@('Public/CelestCharacter.h','Public/CelestArrowProjectile.h','Public/CelestPrototypeCrossbow.h','Public/CelestSoulVisual.h','Private/CelestCharacter.cpp','Private/CelestArrowProjectile.cpp','Private/CelestProjectileSkills.cpp','Private/CelestCreature.cpp','Private/CelestPrototypeCrossbow.cpp','Private/CelestSoulCollection.cpp','Private/CelestSoulVisual.cpp','Private/Tests/CelestSoulCollectionTests.cpp','Private/CelestAssignedSkillIcons.inl')
$jobs=@()
$sourceFiles+=@('Private/CelestTrainingTarget.cpp','Private/CelestPlayerController.cpp','Private/CelestArrowAttacks.cpp','Private/Tests/CelestCrossbowAutoAttackTests.cpp')
foreach($rel in $sourceFiles){$jobs+=@{source=Join-Path $PSScriptRoot ('Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$rel);relative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$rel}}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name);relative='Plugins/CelestFrontendApi/Binaries/Win64/'+$name}}
foreach($job in $jobs){
 $dest=[IO.Path]::GetFullPath((Join-Path $target $job.relative))
 if(!$dest.StartsWith($target+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target escapes project'}
 if(!(Test-Path -LiteralPath $job.source)){throw 'Missing source'}
 if(Test-Path -LiteralPath $dest){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force|Out-Null;Copy-Item -LiteralPath $dest -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $dest) -Force|Out-Null
 Copy-Item -LiteralPath $job.source -Destination $dest -Force
 if((Get-FileHash -LiteralPath $job.source).Hash -ne (Get-FileHash -LiteralPath $dest).Hash){throw 'Copy hash mismatch'}
}
$config=Join-Path $target 'Config/DefaultGame.ini'
Copy-Item -LiteralPath $config -Destination (Join-Path $backup 'DefaultGame.ini')
$text=Get-Content -LiteralPath $config -Raw
$section='[/Script/UnrealEd.ProjectPackagingSettings]'
$line='+DirectoriesToAlwaysCook=(Path="/Game/Combat/VFX/Souls")'
if(!$text.Contains($section)){$text+="`r`n$section`r`n"}
if(!$text.Contains($line)){$text=$text.Replace($section,$section+"`r`n"+$line);Set-Content -LiteralPath $config -Value $text -Encoding utf8}
Write-Output "Soul collection installed with backup: $backup. Normal Dedicated join and live VFX verification still required."
