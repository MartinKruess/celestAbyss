param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path.TrimEnd('\')
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
$running=@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($targetRoot)})
if($running.Count){throw 'Save and close editor and dedicated before installing'}
$testLog=Get-Item (Join-Path $repoRoot 'tmp/level-up-native.log')
$log=Get-Content -LiteralPath $testLog.FullName -Raw
if($log -match 'Result=\{Fail\}' -or $log -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.LevelUp.Threshold\}') {throw 'Successful native tests required'}
$jobs=@()
foreach($source in @('Public/CelestLevelUpVisual.h','Private/CelestLevelUpVisual.cpp','Private/Tests/CelestLevelUpVisualTests.cpp','Private/CelestPlayerState.cpp')){
 $relative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$source
 $jobs+=@{source=(Join-Path $PSScriptRoot $relative);relative=$relative}
}
$contentRoot=Join-Path $PSScriptRoot 'FrontendApiHost/Content'
foreach($folder in @('Combat/LevelUp')){
 foreach($asset in Get-ChildItem -LiteralPath (Join-Path $contentRoot $folder) -Filter '*.uasset' -Recurse){
  $relative='Content/'+[IO.Path]::GetRelativePath($contentRoot,$asset.FullName)
  $jobs+=@{source=$asset.FullName;relative=$relative}
 }
}
foreach($name in @('M_HealingSpark','M_HealingFog_Draft')){
 $relative='Content/Combat/Healing/Drafts/'+$name+'.uasset'
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$relative));relative=$relative}
}
foreach($font in @('CinzelSemibold')){
 $relative='Content/UI/Fonts/'+$font+'.uasset'
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$relative));relative=$relative}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}
}
foreach($job in $jobs){
 if(!(Test-Path -LiteralPath $job.source)){throw ('Source missing: '+$job.source)}
 if((Get-Item -LiteralPath $job.source).LastWriteTimeUtc -gt $testLog.LastWriteTimeUtc){throw ('Source changed after tests: '+$job.source)}
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target outside project'}
}
$backup=Join-Path $targetRoot ('Saved/LevelUpBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 if(Test-Path -LiteralPath $job.target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null;Copy-Item -LiteralPath $job.target -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
 Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 $hash=(Get-FileHash -LiteralPath $job.source).Hash
 if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw 'Installed hash differs'}
 $files+=@{path=$job.target;sha256=$hash}
}
@{backup=$backup;files=$files;installedAtUtc=[DateTime]::UtcNow.ToString('o');personalReview='pending'} | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $repoRoot 'tmp/level-up-installed.json') -Encoding utf8
Write-Output "Level-up installed; backup: $backup"
