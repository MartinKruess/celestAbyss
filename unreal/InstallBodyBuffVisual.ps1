param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
if(@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -like "*$targetRoot*"}).Count){throw 'Close the saved project editor and server before installation.'}
$log=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/body-buff-native.log') -Raw
foreach($test in @('Celest.BodyBuff.Visual','Celest.BodyBuff.Activation','Celest.MovementBuff.Execution','Celest.MovementBuff.Visual','Celest.BuffCatalog.Execution','Celest.ProjectileSkills.Execution')){
    if($log -notmatch ('Test Completed. Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing successful test: $test"}
}
if($log -match 'Test Completed. Result=\{Fail\}'){throw 'Failed native tests'}
$materialLog=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/body-buff-material.log') -Raw
if($materialLog -notmatch '\[CelestPhysicalBuff\] Draft materials saved\.' -or $materialLog -match 'LogPython: Error:'){throw 'Material build failed'}
$jobs=@()
foreach($relative in @('Public/CelestCharacter.h','Public/CelestBodyBuffVisual.h','Private/CelestMovementBuff.cpp',
 'Private/CelestBodyBuffVisual.cpp','Private/CelestBodyBuffVisualModel.cpp','Private/CelestBodyBuffSeeds.inl',
 'Private/Tests/CelestBodyBuffVisualTests.cpp','Private/Tests/CelestBodyBuffProbes.inl')){
 $path='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$relative
 $jobs+=@{source=(Join-Path $PSScriptRoot $path);relative=$path}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/Binaries/Win64/$name");relative="Plugins/CelestFrontendApi/Binaries/Win64/$name"}
}
foreach($name in @('M_PhysicalBuffVeil','M_PhysicalBuffEmber')){
 $path="Content/Combat/SelfBuffs/Drafts/$name.uasset";$jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/$path");relative=$path}
}
$path='Content/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft.uasset'
$jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/$path");relative=$path}
foreach($job in $jobs){
 if(!(Test-Path -LiteralPath $job.source)){throw "Missing source: $($job.source)"}
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid installation path'}
}
$backupRoot=Join-Path $targetRoot ('Saved/BodyBuffVisualBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 $hash=(Get-FileHash -LiteralPath $job.source).Hash
 if(!(Test-Path -LiteralPath $job.target) -or (Get-FileHash -LiteralPath $job.target).Hash -ne $hash){
  if(Test-Path -LiteralPath $job.target){
   $backup=Join-Path $backupRoot $job.relative;New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null
   Copy-Item -LiteralPath $job.target -Destination $backup
  }
  New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
  Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 }
 if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw "Installation mismatch: $($job.relative)"}
 $files+=@{path=$job.target;sha256=$hash}
}
@{files=$files;backup=$backupRoot;tests='6 passed';colors='red physical attack, orange physical defense; magic remains pending'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $repoRoot 'tmp/body-buff-installed.json')
Write-Output "Body buff visuals installed; $($files.Count) files verified and previous versions backed up."
