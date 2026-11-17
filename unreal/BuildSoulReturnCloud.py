"""Dedicated soft return cloud; preserve accepted marker and free soul material."""
from pathlib import Path
import unreal
DEST='/Game/Combat/VFX/Souls'
path=DEST+'/M_SoulReturnCloud'
assets=unreal.EditorAssetLibrary
m=unreal.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(DEST+'/M_SoulEnergy',path)
if not m:raise RuntimeError('Soul cloud material unavailable')
nodes=[n for n in unreal.ObjectIterator(unreal.MaterialExpressionCustom) if n.get_outer()==m]
if len(nodes)!=1:raise RuntimeError('Unexpected return cloud graph')
nodes[0].set_editor_property('code',(Path(__file__).parent/'VFX/SoulReturnCloud.hlsl').read_text())
unreal.MaterialEditingLibrary.recompile_material(m)
if not assets.save_loaded_asset(m):raise RuntimeError('Cloud save failed')
unreal.log('SOUL_RETURN_CLOUD_READY')
