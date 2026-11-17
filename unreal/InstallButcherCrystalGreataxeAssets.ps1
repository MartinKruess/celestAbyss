param([string]$TargetRoot = 'E:/CelestAbyss_UE/CelestAbyss', [switch]$ExecutionerOnly, [switch]$ReviewedAnimationsOnly)
$ErrorActionPreference = 'Stop'
$TargetRoot = (Resolve-Path -LiteralPath $TargetRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $TargetRoot 'CelestAbyss.uproject'))) { throw 'Expected the CelestAbyss game project.' }
$source = Join-Path $PSScriptRoot 'FrontendApiHost/Content'
$shockwaveFolder = 'Combat/Animations/CrystalGreataxe/Skill227BladeUpDown'
$shockwaveHighJumpFolder = 'Combat/Animations/CrystalGreataxe/Skill227HighJumpPreview'
$reviewedFolder = 'Combat/Animations/CrystalGreataxe/Reviewed'
$slamFolder = 'Combat/Animations/CrystalGreataxe/Schmetterschlag'
$dustFolder = 'Combat/Animations/CrystalGreataxe/Erdbeben'
$earthbreakerFolder = 'Combat/Animations/CrystalGreataxe/Erdbrecher'
$executionerFolder = 'Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen'
$weaponEnergyFolder = 'Combat/VFX/WeaponEnergy'
$folders = @('Combat/Weapons/CrystalGreataxe/Draft', 'Combat/Animations/CrystalGreataxe/Stances', $shockwaveFolder, $shockwaveHighJumpFolder, $reviewedFolder, $slamFolder, $dustFolder, $earthbreakerFolder, $executionerFolder, $weaponEnergyFolder)
$shockwaveFiles = @('A_DemonischeSchockwelle_SchneidenSenkrecht.uasset', 'LS_DemonischeSchockwelle_SchneidenSenkrecht.uasset',
    'SM_227_MistStream.uasset', 'M_227_MistStream.uasset', 'M_227_DustPreview.uasset')
$runtimePackages = @{
    $executionerFolder = @('A_ZornDesHenkers_TiefesAusholen_Draft.uasset', 'LS_ZornDesHenkers_TiefesAusholen.uasset',
        'M_Henker_WeicherSchleier.uasset', 'M_Henker_Energieabfluss.uasset', 'M_Henker_Einschlagmulde.uasset')
    $weaponEnergyFolder = @('M_WeaponEnergyAura.uasset', 'MI_WeaponEnergyAura_Henker.uasset',
        'M_WeaponBladeWake.uasset', 'MI_WeaponBladeWake_Henker.uasset',
        'MI_WeaponBladeWake_Schaedelspalter.uasset', 'MI_WeaponBladeWake_Schmetterschlag.uasset')
    $shockwaveFolder = $shockwaveFiles
    $shockwaveHighJumpFolder = @('A_DemonischeSchockwelle_Hochsprung.uasset', 'LS_DemonischeSchockwelle_Hochsprung.uasset')
    $reviewedFolder = @('A_Butcher_87_ChargeC.uasset')
    $slamFolder = @('A_Schmetterschlag_Draft.uasset', 'LS_Schmetterschlag.uasset', 'M_Erdspalte.uasset',
        'SM_Schmetterschlag_Bruchkante.uasset', 'SM_Schmetterschlag_Bruchkante_Auslauf.uasset',
        'M_Bruchkante_Erde.uasset', 'M_Bruchkante_Stein.uasset', 'M_Bruchkante_Bruch.uasset', 'M_Bruchkante_Tiefe.uasset')
    $dustFolder = @('SM_Erdbeben_Staubwellen.uasset', 'M_Erdbeben_Staubwellen.uasset')
    $earthbreakerFolder = @('A_Erdbrecher_Draft.uasset', 'LS_Erdbrecher.uasset', 'M_Erdbrecher_ProbeBoden.uasset') +
        @(0..13 | ForEach-Object { 'SM_Erdbrecher_Platte_{0:00}.uasset' -f $_ })
}
if ($ExecutionerOnly -and $ReviewedAnimationsOnly) { throw 'Select one installation scope.' }
if ($ExecutionerOnly) { $folders = @($executionerFolder, $weaponEnergyFolder) }
if ($ReviewedAnimationsOnly) { $folders = @($shockwaveHighJumpFolder, $reviewedFolder) }
foreach ($folder in $folders | Where-Object { $runtimePackages.ContainsKey($_) }) {
    foreach ($name in $runtimePackages[$folder]) {
        $packageFolder = if ($folder -eq $earthbreakerFolder -and $name -match '^(SM_|M_)') { "$folder/Boden" } else { $folder }
        if (!(Test-Path -LiteralPath (Join-Path $source "$packageFolder/$name") -PathType Leaf)) {
            throw "Missing Butcher runtime package: $folder/$name"
        }
    }
}
$backup = Join-Path $TargetRoot ('Saved/CrystalGreataxeBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$installed = 0
foreach ($folder in $folders) {
    $origin = Join-Path $source $folder
    foreach ($file in Get-ChildItem -LiteralPath $origin -File -Recurse) {
        if ($runtimePackages.ContainsKey($folder) -and $file.Name -notin $runtimePackages[$folder]) { continue }
        $relative = Join-Path "Content/$folder" ([IO.Path]::GetRelativePath($origin, $file.FullName))
        $target = Join-Path $TargetRoot $relative
        $hash = (Get-FileHash -LiteralPath $file.FullName).Hash
        if (Test-Path -LiteralPath $target) {
            if ((Get-FileHash -LiteralPath $target).Hash -eq $hash) { $installed++; continue }
            $saved = Join-Path $backup $relative
            New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null
            Copy-Item -LiteralPath $target -Destination $saved
        }
        New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination $target -Force
        if ((Get-FileHash -LiteralPath $target).Hash -ne $hash) { throw "Hash mismatch for $relative" }
        $installed++
    }
}
$config = Join-Path $TargetRoot 'Config/DefaultGame.ini'
$section = '[/Script/UnrealEd.ProjectPackagingSettings]'
$settings = Get-Content -LiteralPath $config
$cookFolders = @($folders)
if (!$ExecutionerOnly) {
    $cookFolders += @(
        'Combat/Animations/Adventurer/Candidates',
        'SimpleGreatSwordAnim/Animations/Attack/Charge_Attack/Charge_Attack_B',
        'SimpleGreatSwordAnim/Animations/Sit'
    )
}
$missing = @($cookFolders | ForEach-Object { '+DirectoriesToAlwaysCook=(Path="/Game/'+$_+'")' } | Where-Object { $_ -notin $settings })
if ($missing.Count) {
    if ($section -notin $settings) { throw 'No project packaging settings section found.' }
    $saved = Join-Path $backup 'Config/DefaultGame.ini'
    New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null
    Copy-Item -LiteralPath $config -Destination $saved
    $lines = [Collections.Generic.List[string]]::new()
    $lines.AddRange([string[]]$settings)
    $lines.InsertRange($lines.IndexOf($section)+1,[string[]]$missing)
    Set-Content -LiteralPath $config -Value $lines -Encoding utf8
}
Write-Output "Verified $installed crystal greataxe packages in the game project."
