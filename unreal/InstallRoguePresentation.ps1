param(
    [string]$TargetRoot = 'E:/CelestAbyss_UE/CelestAbyss',
    [switch]$IncludePendingButcherChange,
    [switch]$DrawOnly
)
$ErrorActionPreference = 'Stop'
$TargetRoot = (Resolve-Path -LiteralPath $TargetRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $TargetRoot 'CelestAbyss.uproject'))) { throw 'Unexpected game project.' }
$running = Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe' OR Name = 'UnrealEditor-Cmd.exe'" |
    Where-Object { $_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($TargetRoot, [StringComparison]::OrdinalIgnoreCase) }
if ($running) { throw 'The game project or its Dedicated Server is running.' }
$gameDll = Join-Path $TargetRoot 'Plugins/CelestFrontendApi/Binaries/Win64/UnrealEditor-CelestFrontendApi.dll'
$editors = Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue
foreach ($editor in $editors) {
    if ($editor.Modules | Where-Object FileName -eq $gameDll) {
        throw "Unreal process $($editor.Id) has loaded the game plugin. Close that editor before installing."
    }
}

. (Join-Path $PSScriptRoot 'FrontendRelease.ps1')
Assert-FrontendRelease
$sourceRelative = 'Plugins/CelestFrontendApi/Source'
$sourceRoot = Join-Path $PSScriptRoot $sourceRelative
$installedRoot = Join-Path $TargetRoot $sourceRelative
$rogueChanges = @('CelestArrowAttacks.cpp','CelestBreathing.cpp','CelestCharacter.cpp','CelestKnightWeapons.cpp',
    'CelestAdventurerAnimation.cpp','CelestRoguePresentation.h','CelestRogueStances.inl')
if ($IncludePendingButcherChange) { $rogueChanges += 'CelestPhysicalArea.cpp' }
foreach ($file in Get-ChildItem -LiteralPath $sourceRoot -File -Recurse) {
    $relative = [IO.Path]::GetRelativePath($sourceRoot, $file.FullName)
    $installed = Join-Path $installedRoot $relative
    if ($file.Name -notin $rogueChanges -and (!(Test-Path -LiteralPath $installed) -or
        (Get-FileHash -LiteralPath $installed).Hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash)) {
        throw "The game project has a different unrelated source file: $relative"
    }
}
$animationFolder = 'Combat/Animations/Rogue/Stances'
$weaponFolder = 'Combat/Weapons/MeleeReview'
$packages = @(foreach ($state in 'City','Field','Prepare','Fight') { "$animationFolder/A_Rogue_$state.uasset" })
$packages += @(foreach ($name in 'SM_Melee_Dagger','M_Melee_Bronze','M_Melee_Edge','M_Melee_Iron','M_Melee_Leather') { "$weaponFolder/$name.uasset" })
$drawFolder = 'Combat/Animations/WeaponDraw'
$drawPackages = @("$drawFolder/A_Draw_DualDaggers_InPlace.uasset", "$drawFolder/A_Draw_Adventurer.uasset")
$cookFolders = @($animationFolder, $weaponFolder, $drawFolder)
if ($DrawOnly) {
    $packages = $drawPackages
    $cookFolders = @($drawFolder)
} else {
    $packages += $drawPackages
}
$hostContent = Join-Path $PSScriptRoot 'FrontendApiHost/Content'
$backup = Join-Path $TargetRoot ('Saved/RoguePresentationBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$jobs = foreach ($package in $packages) {
    $source = Join-Path $hostContent $package
    $destination = Join-Path $TargetRoot "Content/$package"
    $hash = (Get-FileHash -LiteralPath $source).Hash
    if (!(Test-Path -LiteralPath $destination) -or (Get-FileHash -LiteralPath $destination).Hash -ne $hash) {
        @{Source=$source; Target=$destination; Backup=(Join-Path $backup "Content/$package"); Hash=$hash}
    }
}
$config = Join-Path $TargetRoot 'Config/DefaultGame.ini'
$section = '[/Script/UnrealEd.ProjectPackagingSettings]'
$settings = Get-Content -LiteralPath $config
$cook = @($cookFolders | ForEach-Object { '+DirectoriesToAlwaysCook=(Path="/Game/'+$_+'")' } |
    Where-Object { $_ -notin $settings })
foreach ($job in $jobs) {
    if (Test-Path -LiteralPath $job.Target) {
        New-Item -ItemType Directory -Path (Split-Path $job.Backup) -Force | Out-Null
        Copy-Item -LiteralPath $job.Target -Destination $job.Backup
    }
}
if ($cook.Count) {
    New-Item -ItemType Directory -Path (Join-Path $backup 'Config') -Force | Out-Null
    Copy-Item -LiteralPath $config -Destination (Join-Path $backup 'Config/DefaultGame.ini')
}
foreach ($job in $jobs) {
    New-Item -ItemType Directory -Path (Split-Path $job.Target) -Force | Out-Null
    Copy-Item -LiteralPath $job.Source -Destination $job.Target -Force
    if ((Get-FileHash -LiteralPath $job.Target).Hash -ne $job.Hash) { throw "Hash mismatch: $($job.Target)" }
}
if ($cook.Count) { Add-Content -LiteralPath $config -Value (@('', $section) + $cook) }
& (Join-Path $PSScriptRoot 'InstallFrontendPlugin.ps1') -TargetRoot $TargetRoot
Write-Output "Verified all Rogue runtime packages. Asset backup: $backup"
