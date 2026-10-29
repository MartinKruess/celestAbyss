param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$projectRootResolved=(Resolve-Path -LiteralPath $ProjectRoot).Path
if(!(Test-Path -LiteralPath (Join-Path $projectRootResolved 'CelestAbyss.uproject'))){throw 'Expected CelestAbyss project not found'}
$running=Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -like "*$projectRootResolved*"}
if($running){throw 'Close the project editor before installing its plugin DLL.'}
$manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UI/Icons/Skills/assigned-icons.json') -Raw | ConvertFrom-Json
$report=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'FrontendApiHost/Saved/skill-icons-import.json') -Raw | ConvertFrom-Json
if($report.count -ne $manifest.icons.Count){throw 'Imported asset count mismatch'}
$jobs=@()
foreach($icon in $manifest.icons){
    $name=$icon.assetName+'.uasset'
    $jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/Content/UI/Icons/Skills/Assigned/$name");relative="Content/UI/Icons/Skills/Assigned/$name"}
}
foreach($name in @('CelestSkillIcons.h','CelestAssignedSkillIcons.inl','CelestSkillNodeWidget.cpp','CelestItemSlotWidget.cpp','Tests/CelestSkillIconTests.cpp')){
    $relative="Source/CelestFrontendApi/Private/$name"
    $jobs+=@{source=(Join-Path $PSScriptRoot "Plugins/CelestFrontendApi/$relative");relative="Plugins/CelestFrontendApi/$relative"}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
    $jobs+=@{source=(Join-Path $PSScriptRoot "FrontendApiHost/Binaries/Win64/$name");relative="Plugins/CelestFrontendApi/Binaries/Win64/$name"}
}
foreach($job in $jobs){if(!(Test-Path -LiteralPath $job.source)){throw "Missing source: $($job.source)"}}
$backupRoot=Join-Path $projectRootResolved ('Saved/SkillIconInstallBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$installed=@()
foreach($job in $jobs){
    $target=Join-Path $projectRootResolved $job.relative
    $sourceHash=(Get-FileHash -LiteralPath $job.source -Algorithm SHA256).Hash
    if((Test-Path -LiteralPath $target) -and (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -eq $sourceHash){
        $installed+=@{path=$target;sha256=$sourceHash}
        continue
    }
    if(Test-Path -LiteralPath $target){
        $backup=Join-Path $backupRoot $job.relative
        New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null
        Copy-Item -LiteralPath $target -Destination $backup
    }
    New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
    Copy-Item -LiteralPath $job.source -Destination $target -Force
    $hash=(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
    if($hash -ne (Get-FileHash -LiteralPath $job.source -Algorithm SHA256).Hash){throw "Copy verification failed: $target"}
    $installed+=@{path=$target;sha256=$hash}
}
$config=Join-Path $projectRootResolved 'Config/DefaultGame.ini'
$text=[System.IO.File]::ReadAllText($config)
if(!$text.Contains('DirectoriesToAlwaysCook=(Path="/Game/UI/Icons/Skills/Assigned")')){
    $backup=Join-Path $backupRoot 'Config/DefaultGame.ini'
    New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null
    Copy-Item -LiteralPath $config -Destination $backup
    $text+="`r`n[/Script/UnrealEd.ProjectPackagingSettings]`r`n+DirectoriesToAlwaysCook=(Path=`"/Game/UI/Icons/Skills/Assigned`")`r`n"
    [System.IO.File]::WriteAllText($config,$text,[System.Text.UTF8Encoding]::new($false))
}
@{projectRoot=$projectRootResolved;count=$manifest.icons.Count;icons=$manifest.icons;backupRoot=$backupRoot;installedAtUtc=[DateTime]::UtcNow.ToString('o');files=$installed;nativeValidation='pending'} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $repoRoot 'SkillImages/unreal-installation.json') -Encoding utf8
Write-Output "Installed $($manifest.icons.Count) skill textures and shared icon lookup in $projectRootResolved; previous files backed up at $backupRoot"
