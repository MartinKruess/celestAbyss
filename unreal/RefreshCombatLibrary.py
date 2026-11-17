"""Refresh the running 5.8 editor after adding the checked library; no gameplay changes."""
import json
from pathlib import Path
import unreal

stage=Path('D:/Projects/celestAbyss/tmp/CombatLibraryMigration')
roots=['/Game/'+name for name in ['Weapon_Shield_Animations','Weapon_Pack','InfinityBladeWeapons','InfinityBladeEffects','AdvancedMagicFX13','MegaMagicVFXBundle']]
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(roots,True)
selection=json.loads((stage/'selection.json').read_text(encoding='utf-8'))
missing=[name for name in selection['selected'] if not unreal.EditorAssetLibrary.does_asset_exist(name)]
if missing:
    raise RuntimeError('Live editor cannot see imported assets: '+str(missing))
unreal.EditorAssetLibrary.sync_browser_to_objects(['/Game/Weapon_Shield_Animations/Animations/Anim_Weapon_Shield_Attack_01'])
(stage/'live-editor.json').write_text(json.dumps({'visible_selected_assets':len(selection['selected']),'missing':missing},indent=2),encoding='utf-8')
unreal.log('[CelestCombatLibrary] All selected migrated assets visible in the running 5.8 editor; gameplay unchanged.')
