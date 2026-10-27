"""Load and upgrade the migrated library in isolated 5.8 staging, never the source project."""
import json
from pathlib import Path
import unreal

stage=Path('D:/Projects/celestAbyss/tmp/CombatLibraryMigration')
selection=json.loads((stage/'selection.json').read_text(encoding='utf-8'))
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
results=[]
for name in selection['selected']:
    asset=unreal.load_asset(name)
    if asset is None:
        raise RuntimeError('Cannot load migrated asset in 5.8: '+name)
    entry={'package':name,'class':asset.get_class().get_name()}
    if isinstance(asset,unreal.AnimSequence):
        entry['seconds']=asset.get_play_length()
        entry['skeleton']=asset.get_editor_property('skeleton').get_path_name()
    results.append(entry)
# Save imported packages only in staging, upgrading serialization to 5.8.
for path in sorted((stage/'Content').rglob('*.uasset')):
    name='/Game/'+path.relative_to(stage/'Content').with_suffix('').as_posix()
    asset=unreal.load_asset(name)
    if asset is None or not unreal.EditorAssetLibrary.save_loaded_asset(asset,False):
        raise RuntimeError('Cannot upgrade migrated dependency: '+name)
report={'validated':results,'assets':len(list((stage/'Content').rglob('*.uasset'))),'errors':[]}
(stage/'validation58.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('[CelestCombatLibrary] 5.8 validated and upgraded '+str(report['assets'])+' assets.')
