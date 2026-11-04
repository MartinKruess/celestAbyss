$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$target='E:/CelestAbyss_UE/CelestAbyss'
$log=Get-Content "$repo/tmp/knight-weapons-native.log" -Raw
foreach($name in @('Celest.ShieldSkills.Execution','Celest.AutoAttack.Melee')){if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')){throw "Missing success: $name"}}
$running=Get-CimInstance Win32_Process | Where-Object {$_.Name -in @('UnrealEditor.exe','UnrealEditor-Cmd.exe') -and $_.CommandLine -like '*CelestAbyss_UE*'}
if($running){throw 'Target editor/server must be closed'}
$backup=Join-Path $target ('Saved/KnightWeaponsBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
$jobs=@()
foreach($name in @('Private/CelestCharacter.cpp','Private/CelestKnightWeapons.cpp','Public/CelestKnightWeapons.h')){$rel='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$name;$jobs+=@{source=Join-Path $PSScriptRoot $rel;relative=$rel}}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name);relative='Plugins/CelestFrontendApi/Binaries/Win64/'+$name}}
$rel='Content/Combat/Weapons/Knight/Prototype'
foreach($f in Get-ChildItem "$repo/tmp/DownloadedAnimationReview/$rel" -File){$jobs+=@{source=$f.FullName;relative=$rel+'/'+$f.Name}}
$jobs+=@{source="$repo/tmp/DownloadedAnimationReview/Content/Combat/Previews/L_KnightWeapons.umap";relative='Content/Combat/Previews/L_KnightWeapons.umap'}
foreach($job in $jobs){
 $dest=Join-Path $target $job.relative
 if(Test-Path $dest){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force|Out-Null;Copy-Item -LiteralPath $dest -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $dest) -Force|Out-Null;Copy-Item -LiteralPath $job.source -Destination $dest -Force
 if((Get-FileHash $job.source).Hash -ne (Get-FileHash $dest).Hash){throw 'Hash mismatch'}
 if($job.relative -like 'Content/*'){$hostDest=Join-Path $PSScriptRoot ('FrontendApiHost/'+$job.relative);New-Item -ItemType Directory -Path (Split-Path $hostDest) -Force|Out-Null;Copy-Item -LiteralPath $job.source -Destination $hostDest -Force}
}
$config=Join-Path $target 'Config/DefaultGame.ini';New-Item -ItemType Directory -Path $backup -Force|Out-Null;Copy-Item $config (Join-Path $backup 'DefaultGame.ini')
$text=Get-Content $config -Raw;$line='+DirectoriesToAlwaysCook=(Path="/Game/Combat/Weapons/Knight/Prototype")'
if(!$text.Contains($line)){Add-Content $config ("`r`n[/Script/UnrealEd.ProjectPackagingSettings]`r`n"+$line)}
Write-Output "Knight weapon prototypes installed. Backup: $backup"
