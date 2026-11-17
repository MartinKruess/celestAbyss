"""Stage the user-approved Wizard animation library and preview dependencies for retargeting."""
import json
from pathlib import Path
import unreal

stage=Path('D:/Projects/celestAbyss/tmp/WizardAnimationReview')
source=Path(unreal.Paths.project_content_dir()).resolve()
names=sorted(file.stem for file in (source/'BattleWizardPolyart/Animations').glob('*.uasset'))
packages=['/Game/BattleWizardPolyart/Animations/'+name for name in names]
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
metadata=[]
for name in packages:
    asset=unreal.load_asset(name)
    if not isinstance(asset,unreal.AnimSequence): raise RuntimeError('Missing spell: '+name)
    metadata.append({'package':name,'seconds':asset.get_play_length(),'frames':unreal.AnimationLibrary.get_num_frames(asset),'skeleton':asset.get_editor_property('skeleton').get_path_name()})
packages+=['/Game/BattleWizardPolyart/Meshes/WizardSM']
options=unreal.MigrationOptions()
options.set_editor_property('asset_conflict',unreal.AssetMigrationConflict.SKIP)
unreal.AssetToolsHelpers.get_asset_tools().migrate_packages(packages,str(stage/'Content'),options)
(stage/'candidates.json').write_text(json.dumps(metadata,indent=2),encoding='utf-8')
unreal.log('[CelestWizard] Wizard animation library staged for review; no game content changed.')
