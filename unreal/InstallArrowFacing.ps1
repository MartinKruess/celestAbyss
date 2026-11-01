param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
if(@(Get-Process -Name UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count){throw 'Close Unreal before installation'}
$log=Get-Item (Join-Path $repoRoot 'tmp/arrow-facing-native.log')
$text=Get-Content -LiteralPath $log.FullName -Raw
foreach($test in @('Celest.Hunter.SmoothFacing','Celest.Hunter.Effects','Celest.Arrow.Execution','Celest.Skills.BoundShot','Celest.Skills.Stealth')){
 if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing native success: $test"}
}
if($text -match 'Result=\{Fail\}'){throw 'Native regression failed'}
$jobs=@()
foreach($source in @('Public/CelestCharacter.h','Public/CelestArrowFacing.h','Private/CelestCharacter.cpp','Private/CelestArrowAttacks.cpp','Private/Tests/CelestArrowFacingTests.cpp')){
 $relative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$source
 $jobs+=@{source=(Join-Path $PSScriptRoot $relative);relative=$relative}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}}
$backup=Join-Path $targetRoot ('Saved/ArrowFacingBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 $target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target outside project'}
 if((Get-Item -LiteralPath $job.source).LastWriteTimeUtc -gt $log.LastWriteTimeUtc){throw 'Source changed since tests'}
 if(Test-Path -LiteralPath $target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null;Copy-Item -LiteralPath $target -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
 Copy-Item -LiteralPath $job.source -Destination $target -Force
 $hash=(Get-FileHash -LiteralPath $job.source).Hash
 if((Get-FileHash -LiteralPath $target).Hash -ne $hash){throw 'Installed hash mismatch'}
 $files+=@{path=$target;sha256=$hash}
}
@{backup=$backup;files=$files;nativeValidation='passed';visibleReview='pending'}|ConvertTo-Json -Depth 5|Set-Content (Join-Path $repoRoot 'tmp/arrow-facing-installed.json') -Encoding utf8
Write-Output 'Smooth hunter turning installed with verified hashes and backup.'
