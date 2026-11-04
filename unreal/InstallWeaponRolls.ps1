param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$target=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $target 'CelestAbyss.uproject'))){throw 'Unexpected target'}
$running=Get-CimInstance Win32_Process | Where-Object {$_.Name -in @('UnrealEditor.exe','UnrealEditor-Cmd.exe') -and $_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($target)}
if($running){throw 'Save and close the target editor and Dedicated before installation'}
$native=Get-Item "$repo/tmp/weapon-roll-native.log"
$log=Get-Content $native.FullName -Raw
if($log -match 'Result=\{Fail\}'){throw 'Native failure'}
foreach($name in @('Celest.Animation.WeaponRolls','Celest.Skills.BoundShot','Celest.Skills.GoodReflexesDash','Celest.Skills.Stealth','Celest.AutoAttack.Crossbow','Celest.Arrow.Execution','Celest.Animation.WeaponLocomotion','Celest.LevelUp.Threshold')){
 if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')){throw "Missing test: $name"}
}
$jobs=@()
foreach($source in @('Public/CelestOriginalRoll.h','Public/CelestCharacter.h','Private/CelestOriginalRoll.cpp','Private/CelestBoundShot.cpp','Private/CelestDash.cpp','Private/CelestCharacter.cpp','Private/Tests/CelestWeaponRollTests.cpp','Private/Tests/CelestBoundShotTests.cpp')){
 $rel='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$source
 $jobs+=@{source=Join-Path $PSScriptRoot $rel;relative=$rel}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name);relative='Plugins/CelestFrontendApi/Binaries/Win64/'+$name}
}
foreach($name in @('A_Bow_Roll','A_Crossbow_Roll')){
 $rel='Content/Combat/Animations/WeaponRolls/'+$name+'.uasset'
 $jobs+=@{source=Join-Path $PSScriptRoot ('FrontendApiHost/'+$rel);relative=$rel}
}
$dll=Get-Item (Join-Path $PSScriptRoot 'FrontendApiHost/Binaries/Win64/UnrealEditor-CelestFrontendApi.dll')
if($native.LastWriteTimeUtc -lt $dll.LastWriteTimeUtc){throw 'Tests predate build'}
$backup=Join-Path $target ('Saved/WeaponRollBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
foreach($job in $jobs){
 if((Get-Item $job.source).LastWriteTimeUtc -gt $native.LastWriteTimeUtc){throw 'Source changed after tests'}
 $dest=[IO.Path]::GetFullPath((Join-Path $target $job.relative))
 if(!$dest.StartsWith($target+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target escapes project'}
 if(Test-Path -LiteralPath $dest){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force|Out-Null;Copy-Item -LiteralPath $dest -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $dest) -Force|Out-Null
 Copy-Item -LiteralPath $job.source -Destination $dest -Force
 if((Get-FileHash $job.source).Hash -ne (Get-FileHash $dest).Hash){throw 'Hash mismatch'}
}
$config=Join-Path $target 'Config/DefaultGame.ini'
Copy-Item -LiteralPath $config -Destination (Join-Path $backup 'DefaultGame.ini')
$text=Get-Content $config -Raw
$section='[/Script/UnrealEd.ProjectPackagingSettings]'
$line='+DirectoriesToAlwaysCook=(Path="/Game/Combat/Animations/WeaponRolls")'
if(!$text.Contains($section)){$text+="`r`n$section`r`n"}
if(!$text.Contains($line)){$text=$text.Replace($section,$section+"`r`n"+$line);Set-Content $config $text -Encoding utf8}
Write-Output "Weapon rolls installed with backup: $backup. Normal Dedicated join and visual review remain required."
