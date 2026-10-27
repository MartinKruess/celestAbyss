"""Copy the existing Quinn target to isolated review so retargeting does not touch game assets."""
from pathlib import Path
import unreal

stage=Path('D:/Projects/celestAbyss/tmp/WizardAnimationReview')
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options=unreal.MigrationOptions()
options.set_editor_property('asset_conflict',unreal.AssetMigrationConflict.SKIP)
unreal.AssetToolsHelpers.get_asset_tools().migrate_packages(['/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'],str(stage/'Content'),options)
unreal.log('[CelestWizard] Existing Quinn copied to isolated review; original untouched.')
