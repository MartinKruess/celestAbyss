"""Run in the 5.2 source project: migrate selected packages and dependencies to staging."""
import json
from pathlib import Path
import unreal

REPO=Path('D:/Projects/celestAbyss')
STAGE=REPO/'tmp/CombatLibraryMigration'
source=Path(unreal.Paths.project_content_dir()).resolve()
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
selected=set()
def choose(relative):
    path=source/relative
    if not path.is_file():
        raise RuntimeError('Selected asset missing: '+relative)
    selected.add('/Game/'+path.relative_to(source).with_suffix('').as_posix())

for asset in (source/'Weapon_Shield_Animations').rglob('*.uasset'):
    choose(asset.relative_to(source).as_posix())
for name in ['Dagger_1','Dagger_2','Shield','Sword','Mace','GreatHammer']:
    choose('Weapon_Pack/Skeletal_Mesh/SK_'+name+'.uasset')
for relative in [
    'Staff/StaticMesh/SM_Stf_StaffofAncients',
    'Blade/Swords/Blade_SwordA/SK_Blade_SwordA',
    'Blade/Axes/Blade_GreatBlade/SK_Blade_GreatBlade',
    'Dual_Blade/Dual_Blade_WrappedDeath/SK_Dual_Blade_WrappedDeath',
]:
    choose('InfinityBladeWeapons/Weapons/'+relative+'.uasset')
for relative in [
    'FX_Combat_Base/charge/P_OneShotChargeUp',
    'FX_Combat_Base/Impact/P_Impact_Enemy_Fire_Strong',
    'FX_Combat_Base/Impact/P_Impact_Enemy_Ice_Strong',
    'FX_Combat_Ice/Impact/P_Impact_Ice',
    'FX_Combat_Lightning/P_LineToPoint_Proj_Lightning_00',
]:
    choose('InfinityBladeEffects/Effects/'+relative+'.uasset')
for asset in (source/'InfinityBladeEffects/Effects/FX_Skill_TeleCharge').glob('P_*.uasset'):
    choose(asset.relative_to(source).as_posix())
for relative in [
    'AdvancedMagicFX13/Particles/Niagara/NS_ky_burstBall1',
    'AdvancedMagicFX13/Particles/Niagara/NS_ky_burstBall2',
    'MegaMagicVFXBundle/VFX/MagicalExplosionsVFX/VFX/EnergyBlast/Systems/N_EnergyBlastCharged',
    'MegaMagicVFXBundle/VFX/MagicAuraVFX/VFX/EnergyShield/Systems/N_EnergyShield',
    'MegaMagicVFXBundle/VFX/MagicAuraVFX/VFX/MagicalBarrier/Systems/N_MagicalBarrier',
]:
    choose(relative+'.uasset')

report={'source':str(source),'stage':str(STAGE),'selected':sorted(selected)}
(STAGE/'selection.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
options=unreal.MigrationOptions()
options.set_editor_property('asset_conflict',unreal.AssetMigrationConflict.SKIP)
unreal.AssetToolsHelpers.get_asset_tools().migrate_packages(sorted(selected),str(STAGE/'Content'),options)
missing=[name for name in selected if not (STAGE/'Content'/(name[6:]+'.uasset')).is_file()]
if missing:
    raise RuntimeError('Migration incomplete: '+str(missing))
report['migrated_files']=[p.relative_to(STAGE/'Content').as_posix() for p in (STAGE/'Content').rglob('*') if p.is_file()]
report['megabytes']=sum(p.stat().st_size for p in (STAGE/'Content').rglob('*') if p.is_file())/1024**2
(STAGE/'migration.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('[CelestCombatLibrary] Migrated '+str(len(selected))+' selected assets with dependencies; '+str(len(report['migrated_files']))+' files.')
