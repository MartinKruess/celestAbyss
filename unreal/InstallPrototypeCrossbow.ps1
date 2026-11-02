param([string]$TargetRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=[IO.Path]::GetFullPath($TargetRoot)
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
if(@(Get-Process -Name UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count){throw 'Close Unreal before installation'}
if(!(Test-Path -LiteralPath (Join-Path $repoRoot 'tmp/prototype-crossbow-assets.json'))){throw 'Crossbow asset validation required'}
$jobs=@()
foreach($rel in @('Public/CelestPrototypeCrossbow.h','Private/CelestPrototypeCrossbow.cpp')){
 $path='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$rel;$jobs+=@{source=(Join-Path $PSScriptRoot $path);relative=$path}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}}
foreach($name in @('BP_PrototypeCrossbow','M_CrossbowWood','M_CrossbowMetal','M_CrossbowString','M_CrossbowBolt')){
 $rel='Content/Combat/Weapons/Crossbows/Prototype/'+$name+'.uasset';$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$rel));relative=$rel}
}
$rel='Content/Combat/Previews/L_PrototypeCrossbow.umap';$jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$rel));relative=$rel}
$backup=Join-Path $targetRoot ('Saved/PrototypeCrossbowBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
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
@{files=$files;backup=$backup;assetValidation='passed';visualReview='pending'}|ConvertTo-Json -Depth 5|Set-Content (Join-Path $repoRoot 'tmp/prototype-crossbow-installed.json') -Encoding utf8
Write-Output 'Prototype crossbow and model review installed.'
