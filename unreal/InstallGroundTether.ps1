param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
if(@(Get-Process -Name UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count){throw 'Close Unreal before installation'}
$test=Get-Content (Join-Path $repoRoot 'tmp/ground-tether-native.log') -Raw
if($test -match 'Result=\{Fail\}' -or $test -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Skills.BoundShot\}'){throw 'Native bow test required'}
$jobs=@()
foreach($rel in @('Public/CelestArrowProjectile.h','Public/CelestBoundTether.h','Public/CelestCharacter.h','Public/CelestCreature.h','Public/CelestSkills.h','Private/CelestArrowProjectile.cpp','Private/CelestBoundShot.cpp','Private/CelestBoundTether.cpp','Private/CelestCreatureDebuffs.cpp','Private/CelestDash.cpp','Private/CelestPlayerController.cpp','Private/CelestPlayProtocol.cpp','Private/CelestProjectileSkills.cpp','Private/Tests/CelestBoundShotTests.cpp','Private/Tests/CelestDashTests.cpp')){
 $path='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$rel;$jobs+=@{source=(Join-Path $PSScriptRoot $path);relative=$path}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}}
$backup=Join-Path $targetRoot ('Saved/HunterBowStatesBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 $target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid target'}
 if(!(Test-Path -LiteralPath $job.source)){throw 'Missing source'}
 if(Test-Path -LiteralPath $target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force|Out-Null;Copy-Item -LiteralPath $target -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $target) -Force|Out-Null
 Copy-Item -LiteralPath $job.source -Destination $target -Force
 $hash=(Get-FileHash -LiteralPath $job.source).Hash;if((Get-FileHash -LiteralPath $target).Hash -ne $hash){throw 'Installed hash mismatch'}
 $files+=@{path=$target;sha256=$hash}
}
@{files=$files;backup=$backup;nativeValidation='passed';visualReview='pending'}|ConvertTo-Json -Depth 5|Set-Content (Join-Path $repoRoot 'tmp/ground-tether-installed.json') -Encoding utf8
Write-Output 'Ground tether and directional dodge installed.'
