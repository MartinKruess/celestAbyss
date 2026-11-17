param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
if(@(Get-Process -Name UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count){throw 'Close editor and dedicated server before installation'}
$log=Get-Content (Join-Path $repoRoot 'tmp/night-hunter-crossbow-native.log') -Raw
if($log -match 'Provide -CelestHunterFixtures'){throw 'Hunter execution test was skipped without fixtures'}
if($log -match 'Result=\{Fail\}'){throw 'Native regressions failed'}
foreach($name in @('Celest.AutoAttack.Crossbow','Celest.AutoAttack.Melee','Celest.Arrow.Execution','Celest.Weapon.PrototypeBow','Celest.Skills.Stealth')){
 if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')){throw "Missing native success: $name"}
}
$sourcePaths=@('Private/Tests/CelestBreathingTests.cpp','Private/CelestArrowProjectile.cpp','Private/CelestProjectileSkills.cpp','Private/CelestPlayProtocol.cpp','Private/CelestCharacterDeath.cpp','Public/CelestSkills.h','Private/CelestCharacter.cpp','Private/CelestArrowAttacks.cpp','Private/CelestPlayerController.cpp','Private/CelestBreathing.cpp','Private/CelestCrossbowPose.h','Private/CelestPrototypeCrossbow.cpp','Public/CelestPrototypeCrossbow.h','Public/CelestArrowProjectile.h','Public/CelestCombatRange.h','Public/CelestCharacter.h','Private/Tests/CelestCrossbowAutoAttackTests.cpp')
$dll=Get-Item (Join-Path $PSScriptRoot 'FrontendApiHost/Binaries/Win64/UnrealEditor-CelestFrontendApi.dll')
if((Get-Item (Join-Path $repoRoot 'tmp/night-hunter-crossbow-native.log')).LastWriteTimeUtc -lt $dll.LastWriteTimeUtc){throw 'Native test log is older than the build'}
$jobs=@()
foreach($rel in $sourcePaths){
 $p='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$rel;$src=Join-Path $PSScriptRoot $p
 if((Get-Item $src).LastWriteTimeUtc -gt $dll.LastWriteTimeUtc){throw 'Build is older than prepared source'}
 $jobs+=@{source=$src;relative=$p}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name);relative='Plugins/CelestFrontendApi/Binaries/Win64/'+$name}
}
foreach($dir in @('Combat/Animations/Crossbow/Working','Combat/Weapons/Crossbows/Prototype')){
 $base=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$dir)
 foreach($file in Get-ChildItem -LiteralPath $base -File){$jobs+=@{source=$file.FullName;relative='Content/'+$dir+'/'+$file.Name}}
}
$jobs+=@{source=Join-Path $PSScriptRoot 'FrontendApiHost/Content/Combat/Previews/L_CrossbowStatesReview.umap';relative='Content/Combat/Previews/L_CrossbowStatesReview.umap'}
$backup=Join-Path $targetRoot ('Saved/NightHunterCrossbowBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
foreach($job in $jobs){
 $target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid target'}
 if(Test-Path -LiteralPath $target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force|Out-Null;Copy-Item -LiteralPath $target -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $target) -Force|Out-Null
 Copy-Item -LiteralPath $job.source -Destination $target -Force
 if((Get-FileHash -LiteralPath $job.source).Hash -ne (Get-FileHash -LiteralPath $target).Hash){throw 'Installed hash mismatch'}
}
$config=Join-Path $targetRoot 'Config/DefaultGame.ini'
Copy-Item -LiteralPath $config -Destination (Join-Path $backup 'DefaultGame.ini')
$text=Get-Content -LiteralPath $config -Raw
$section='[/Script/UnrealEd.ProjectPackagingSettings]'
if(!$text.Contains($section)){$text+="`r`n$section`r`n"}
$lines=@('+DirectoriesToAlwaysCook=(Path="/Game/Combat/Animations/Crossbow/Working")','+DirectoriesToAlwaysCook=(Path="/Game/Combat/Weapons/Crossbows/Prototype")')
foreach($line in $lines){if(!$text.Contains($line)){$text=$text.Replace($section,$section+"`r`n"+$line)}}
Set-Content -LiteralPath $config -Value $text -Encoding utf8
Write-Output "Night hunter crossbow installed; backup: $backup. Dedicated join and visual gameplay validation remain required."
