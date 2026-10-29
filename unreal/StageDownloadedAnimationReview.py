"""Migrate only the existing Quinn preview mesh to an isolated review project."""
from pathlib import Path
import unreal
stage=Path('D:/Projects/celestAbyss/tmp/DownloadedAnimationReview/Content')
stage.mkdir(parents=True,exist_ok=True)
options=unreal.MigrationOptions()
options.set_editor_property('asset_conflict',unreal.AssetMigrationConflict.SKIP)
unreal.AssetToolsHelpers.get_asset_tools().migrate_packages(['/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'],str(stage),options)
unreal.log('[CelestDownloads] Quinn dependencies staged; game assets unchanged.')
