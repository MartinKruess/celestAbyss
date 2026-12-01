$ErrorActionPreference='Stop'
function Get-SlimePoisonAssetNames {
    return @('M_Slime_Poison.uasset','MI_Slime_Poison.uasset','M_Poison_Pigments.uasset','M_Poison_Air.uasset')
}
function Get-SlimePetAssetNames {
    return @('M_Pet_Blue.uasset','MI_Pet_Blue.uasset','M_Pet_Poison.uasset','MI_Pet_Poison.uasset','M_Pet_Metal.uasset','MI_Pet_Metal.uasset','M_Pet_Water.uasset','MI_Pet_Water.uasset','M_Pet_WaterAir.uasset','SM_Pet_Metal_HeadScutes.uasset')
}
function Get-SlimePortraitAssetNames {
    return @('T_CompanionBlueSlime.uasset','T_CompanionGiantBlueSlime.uasset','T_CompanionIronSlime.uasset','T_CompanionPoisonSlime.uasset')
}
function Get-SummonProfileAssetNames {
    return @('DA_BlueSlime_Summon.uasset','DA_BlueSlime_Recall.uasset','M_RecallFragment.uasset')
}
function Get-KnightShieldAssetNames {
    return @(
        'A_Knight_019_Ruestungsbrecher_Quinn.uasset',
        'A_Knight_055_BrecherDesGeistes_Quinn.uasset',
        'A_Knight_094_Schildstoss_Quinn.uasset',
        'A_OneHand_ClubCombo_Quinn.uasset',
        'A_SwordShield_PowerUp_Quinn.uasset'
    )
}
function Get-RelocatedGreatswordAnimationPaths {
    return @(
        'Combat/Animations/CrystalGreataxe/Schmetterschlag/A_Butcher_96_Bodentreffer.uasset',
        'Combat/Animations/Shared/Sitting/A_Sit_Start.uasset',
        'Combat/Animations/Shared/Sitting/A_Sit_Loop.uasset',
        'Combat/Animations/Shared/Sitting/A_Sit_End.uasset'
    )
}
function Get-AssignedItemAssetNames {
    $manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UI/Icons/Items/assigned-icons.json') -Raw | ConvertFrom-Json
    return @($manifest.icons | ForEach-Object { $_.assetName+'.uasset' })
}
function Get-IceLanceV2AssetPaths {
    foreach($name in @('SM_Ferns','SM_Bed','M_Lance09FractureReflection','M_LanceDepthNative_05',
            'M_LanceDendriticRime','M_LanceCoalescingIce') + @(0..7 | ForEach-Object {"SM_Shard$_"})){
        'Combat/VFX/CrystalLance/'+$name+'.uasset'
    }
}
function Get-FrontendSourceHashes {
    $root=Split-Path $PSScriptRoot
    $paths=@(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Plugins/CelestFrontendApi/Source') -Recurse -File | ForEach-Object FullName)
    $paths+=Join-Path $PSScriptRoot 'Plugins/CelestFrontendApi/CelestFrontendApi.uplugin'
    $paths+=Join-Path $PSScriptRoot 'Config/CelestProjectileCollision.ini'
    foreach($name in Get-SlimePoisonAssetNames){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/Creatures/Slimes/Poison/'+$name)}
    foreach($name in Get-SlimePetAssetNames){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/Creatures/Slimes/Pets/'+$name)}
    foreach($name in Get-SummonProfileAssetNames){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/Creatures/Summoning/'+$name)}
    foreach($name in Get-KnightShieldAssetNames){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/Combat/Animations/Shield/'+$name)}
    foreach($name in Get-SlimePortraitAssetNames){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/UI/Icons/Inventory/'+$name)}
    foreach($path in Get-RelocatedGreatswordAnimationPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-IceLanceV2AssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-IceVineAssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-HealerIceAssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-HealerSkillAssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-DruidSkillAssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-LightmageSkillAssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-HerbalistSkillAssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    foreach($path in Get-MageEnergyLoopAssetPaths){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/'+$path)}
    $paths+=Join-Path $PSScriptRoot 'UI/Icons/Items/assigned-icons.json'
    foreach($name in Get-AssignedItemAssetNames){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/UI/Icons/Items/Assigned/'+$name)}
    $result=[ordered]@{}
    foreach($path in ($paths | Sort-Object)){$result[[IO.Path]::GetRelativePath($root,$path).Replace('\','/')]=(Get-FileHash -LiteralPath $path).Hash}
    return $result
}
function Get-HealerIceAssetPaths {
    foreach($name in @('M_IceLance_Pack','M_WaterSphere_Crystal','M_WaterSphere_Liquid','M_WaterSphere_Shards',
        'SM_WaterSphere_Crystal','SM_WaterSphere_Shard0','SM_WaterSphere_Shard1','SM_WaterSphere_Shard2','SM_WaterSphere_Shard3',
        'M_FrostShowerRime','M_FrostShowerSnow','M_PermafrostActivationSnowflake')){
        'Combat/VFX/HealerIce/'+$name+'.uasset'
    }
}
function Get-HealerSkillAssetPaths {
    foreach($name in @('M_LightSwordReviewContinuousAtlas','M_LightSwordReviewRuneField','M_Taming_Ring','M_Taming_WolfLight','SM_LightSwordAtlasContinuousReview','T_LightSwordAtlas','M_FrozenSurface',
            'LS_LunareInkarnation_206','SM_LunarMoon','SM_LunarTrails','M_LunarMoonPearl','M_LunarRisingGold')){
        'Combat/VFX/HealerSkills/'+$name+'.uasset'
    }
}
function Get-DruidSkillAssetPaths {
    return @(
        'Combat/VFX/DruidSkills/M_WindSlasher.uasset',
        'Combat/VFX/DruidSkills/M_WaterPower.uasset',
        'Combat/VFX/DruidSkills/SM_WaterPower.uasset',
        'Combat/VFX/DruidSkills/M_DruidShacklesFlow.uasset',
        'Combat/VFX/DruidSkills/M_DruidShacklesGust.uasset',
        'Combat/VFX/DruidSkills/M_DruidShacklesIntake.uasset',
        'Combat/VFX/DruidSkills/M_DruidManaExplosion.uasset',
        'Combat/VFX/DruidSkills/M_DruidVacuum.uasset',
        'Combat/VFX/DruidSkills/M_DruidElementsFlow.uasset',
        'Combat/VFX/DruidSkills/M_DruidElementsFire.uasset',
        'Combat/VFX/DruidSkills/M_DruidElementsGust.uasset',
        'Combat/VFX/DruidSkills/M_DruidElementsStone.uasset',
        'MegaMagicVFXBundle/VFX/MagicShieldsVFX/Essentials/Textures/T_Wind.uasset',
        'MegaMagicVFXBundle/VFX/MagicalExplosionsVFX/Essentials/Materials/MF_MotionMaterial.uasset',
        'MegaMagicVFXBundle/VFX/MagicalExplosionsVFX/Essentials/Textures/T_TilingNoise.uasset'
    )
}
function Get-LightmageSkillAssetPaths {
    foreach($name in @('M_HeavenJudgementPreview','T_HeavenJudgementAtlas','M_FaithWingsPreview','T_FaithWings',
                      'SM_LuminosBody','SM_LuminosLeft','SM_LuminosRight','SM_FaithWingsPreview',
                      'SM_HolyCrossLightBody','M_HolyCrossLightBody','M_HolyCrossPreview','T_HolyCrossAtlas',
                      'SM_AuroraWavesPreview','M_AuroraWavesPreview','M_AuraSuppressionPreview',
                      'SM_SanctifiedBarrierPreview','M_SanctifiedBarrierPreview')){
        'Combat/VFX/LightmageSkills/'+$name+'.uasset'
    }
    'Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament.uasset'
}
function Get-HerbalistSkillAssetPaths {
    foreach($name in @('M_BallLightningPreview','M_RagingStormCloudPreview','M_RagingStormLightningPreview','M_RagingStormGroundShade')){
        'Combat/VFX/HerbalistSkills/'+$name+'.uasset'
    }
    'Combat/Animations/A_UnarmedMagicThrowLeft.uasset'
}
function Get-IceVineAssetPaths {
    return @(
        'Combat/VFX/IceVines/M_IceVines_FrostedCrystal.uasset',
        'Combat/VFX/IceVines/T_IceVines_SurfaceMasks.uasset'
    )
}
function Get-MageEnergyLoopAssetPaths {
    return @(
        '_SplineVFX/NS/NS_Spline_EnergyLoop.uasset',
        '_SplineVFX/_GenericSource/Material/MI/MI_Vfx_Basic_center_03.uasset',
        '_SplineVFX/_GenericSource/Material/M_Vfx_Basic.uasset',
        '_SplineVFX/_GenericSource/Texture/T_Vfx_BasicDot.uasset',
        '_SplineVFX/_GenericSource/Texture/T_Vfx_center_03.uasset'
    )
}
function Get-FrontendReleaseHashes {
    $result=Get-FrontendSourceHashes
    foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
        $path=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name)
        $result['binary/'+$name]=(Get-FileHash -LiteralPath $path).Hash
    }
    return $result
}
function Assert-FrontendHashes($Expected,$Actual) {
    if(($Expected | ConvertTo-Json -Compress -Depth 4) -cne ($Actual | ConvertTo-Json -Compress -Depth 4)){throw 'Source/binary hashes differ from the reviewed build or tests. Rebuild and rerun checks.'}
}
function Assert-FrontendBuild {
    $manifest=Get-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'tmp/frontend-build-manifest.json') -Raw | ConvertFrom-Json -AsHashtable
    $current=Get-FrontendReleaseHashes
    Assert-FrontendHashes $manifest.hashes $current
    return $current
}
function Write-FrontendTestProof([string]$Suite,$Before) {
    Assert-FrontendHashes $Before (Get-FrontendReleaseHashes)
    @{suite=$Suite;hashes=$Before;testedAtUtc=[DateTime]::UtcNow.ToString('o')} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) ('tmp/frontend-proof-'+$Suite+'.json'))
}
function Assert-FrontendRelease {
    $current=Assert-FrontendBuild
    foreach($suite in @('combat','http')) {
        $proof=Get-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) ('tmp/frontend-proof-'+$suite+'.json')) -Raw | ConvertFrom-Json -AsHashtable
        if($proof.suite -ne $suite){throw 'Unexpected test suite'}
        Assert-FrontendHashes $proof.hashes $current
    }
}
