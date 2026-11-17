param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
$running=@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -like "*$targetRoot*"})
if($running.Count){throw 'Close the saved project editor and server before installing the native plugin.'}
$log=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/movement-buff-native.log') -Raw
foreach($test in @('Celest.MovementBuff.Execution','Celest.MovementBuff.Visual','Celest.BuffCatalog.Execution','Celest.ProjectileSkills.Execution')){
    if($log -notmatch ('Test Completed. Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing successful test: $test"}
}
if($log -match 'Test Completed. Result=\{Fail\}'){throw 'Failed native tests'}
$materialLog=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/movement-buff-material.log') -Raw
if($materialLog -notmatch '\[CelestMovementBuff\] Runtime movement material saved\.' -or $materialLog -match 'LogPython: Error:|Failed to compile Material'){throw 'Material build failed'}
$jobs=@()
foreach($relative in @(
 'Public/CelestCharacter.h','Public/CelestMovementBuffVisual.h',
 'Private/CelestCharacter.cpp','Private/CelestMovementBuff.cpp','Private/CelestMovementBuffVisual.cpp',
 'Private/CelestMovementBuffVisualModel.cpp','Private/CelestMovementBuffSeeds.inl',
 'Private/Tests/CelestMovementBuffTests.cpp','Private/Tests/CelestMovementBuffVisualTests.cpp','Private/Tests/CelestMovementBuffProbes.inl')){
    $path='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$relative
    $jobs+=@{source=(Join-Path $PSScriptRoot $path);relative=$path}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
    $jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/Binaries/Win64/$name");relative="Plugins/CelestFrontendApi/Binaries/Win64/$name"}
}
foreach($name in @('M_SelfBuffBeam','M_SelfBuffGlow','M_MovementBuffMoteSoft')){
    $path="Content/Combat/SelfBuffs/Drafts/$name.uasset"
    $jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/$path");relative=$path}
}
$path='Content/Combat/Animations/Prototypes/A_SelfBuffGather_Draft.uasset'
$jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/$path");relative=$path}
# Preflight every path before making any changes.
foreach($job in $jobs){
    if(!(Test-Path -LiteralPath $job.source)){throw "Missing source: $($job.source)"}
    $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
    if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid installation path'}
}
$backupRoot=Join-Path $targetRoot ('Saved/MovementBuffVisualBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
    $hash=(Get-FileHash -LiteralPath $job.source).Hash
    if(!(Test-Path -LiteralPath $job.target) -or (Get-FileHash -LiteralPath $job.target).Hash -ne $hash){
        if(Test-Path -LiteralPath $job.target){
            $backup=Join-Path $backupRoot $job.relative
            New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null
            Copy-Item -LiteralPath $job.target -Destination $backup
        }
        New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
        Copy-Item -LiteralPath $job.source -Destination $job.target -Force
    }
    if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw "Installation hash mismatch: $($job.relative)"}
    $files+=@{path=$job.target;sha256=$hash}
}
@{files=$files;backup=$backupRoot;nativeTests='4 passed';personalPlayTest='deferred until user returns'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $repoRoot 'tmp/movement-buff-installed.json')
Write-Output "Movement buff visual installed; $($files.Count) files verified and existing files backed up."
