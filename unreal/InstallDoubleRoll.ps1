param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
if(@(Get-Process -Name UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count){throw 'Close Unreal before installation'}
if((Get-Content (Join-Path $repoRoot 'tmp/double-roll-tests.log') -Raw) -notmatch 'All eight ground-tether regression groups passed'){throw 'Native regressions required'}
$paths=@('Public/CelestOriginalRoll.h','Private/CelestOriginalRoll.cpp','Private/CelestDash.cpp','Private/CelestBoundShot.cpp','Private/Tests/CelestBoundShotTests.cpp')|ForEach-Object {'Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$_}
$backup=Join-Path $targetRoot ('Saved/DoubleRollBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$jobs=@($paths|ForEach-Object {@{source=Join-Path $PSScriptRoot $_;relative=$_}})
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name);relative='Plugins/CelestFrontendApi/Binaries/Win64/'+$name}}
foreach($job in $jobs){
 $target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid target'}
 if(Test-Path -LiteralPath $target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force|Out-Null;Copy-Item -LiteralPath $target -Destination $saved}
 Copy-Item -LiteralPath $job.source -Destination $target -Force
 if((Get-FileHash -LiteralPath $job.source).Hash -ne (Get-FileHash -LiteralPath $target).Hash){throw 'Installed hash mismatch'}
}
@{backup=$backup;playRate=2;nativeValidation='passed';visualReview='pending'}|ConvertTo-Json|Set-Content (Join-Path $repoRoot 'tmp/double-roll-installed.json')
Write-Output 'Double-speed dodge roll installed with backup.'
