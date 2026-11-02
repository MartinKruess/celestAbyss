param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
if(@(Get-Process -Name UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count){throw 'Close Unreal before installation'}
$test=Get-Content (Join-Path $repoRoot 'tmp/bow-states-native.log') -Raw
if($test -match 'Result=\{Fail\}' -or $test -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.Weapon.PrototypeBow\}'){throw 'Native bow test required'}
$jobs=@()
foreach($rel in @('Public/CelestPrototypeBow.h','Public/CelestCharacter.h','Private/CelestCharacter.cpp','Private/CelestPrototypeBow.cpp','Private/CelestPlayerController.cpp','Private/CelestArrowAttacks.cpp','Private/CelestBreathing.cpp','Private/Tests/CelestPrototypeBowTests.cpp')){
 $path='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$rel;$jobs+=@{source=(Join-Path $PSScriptRoot $path);relative=$path}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}}
foreach($name in @('Ready','Prepare','Fight')){
 $rel='Content/Combat/Animations/Bow/Drafts/A_Bow'+$name+'_Draft.uasset';$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$rel));relative=$rel}
}
$rel='Content/Combat/Previews/L_HunterBowStates.umap';$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$rel));relative=$rel}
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
@{files=$files;backup=$backup;nativeValidation='passed';visualReview='pending'}|ConvertTo-Json -Depth 5|Set-Content (Join-Path $repoRoot 'tmp/bow-states-installed.json') -Encoding utf8
Write-Output 'Hunter bow states installed.'
