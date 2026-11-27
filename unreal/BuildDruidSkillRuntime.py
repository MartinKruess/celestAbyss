"""Bake the reviewed Wind Slasher and Power of Water VFX into the runtime host."""
from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from WaterPowerPreview import water_buffers, water_material
from WindSlasherPreview import WIND_TEXTURE, wind_material


assert Path(u.Paths.project_dir()).resolve() == Path(__file__).resolve().parent / "FrontendApiHost"
DEST = "/Game/Combat/VFX/DruidSkills"
assets = u.EditorAssetLibrary


def bake_material(source, name):
    path = f"{DEST}/{name}"
    result = assets.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(
        source.get_path_name(), path)
    assert result and assets.save_loaded_asset(result, False), path
    return result


texture = u.load_asset(WIND_TEXTURE)
assert texture, WIND_TEXTURE
bake_material(wind_material(texture), "M_WindSlasher")
water = bake_material(water_material(), "M_WaterPower")
mesh = u.new_object(u.DynamicMesh)
u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, water_buffers())
path = f"{DEST}/SM_WaterPower"
if assets.does_asset_exist(path):
    result = assets.load_asset(path)
else:
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    result, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, options)
    assert outcome == u.GeometryScriptOutcomePins.SUCCESS
copy = u.GeometryScriptCopyMeshToAssetOptions()
copy.generate_lightmap_u_vs = u.GeometryScriptGenerateLightmapUVOptions.DO_NOT_GENERATE_LIGHTMAP_U_VS
_, outcome = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(mesh, result, copy, u.GeometryScriptMeshWriteLOD())
assert outcome == u.GeometryScriptOutcomePins.SUCCESS
result.set_material(0, water)
assert assets.save_loaded_asset(result, False)
u.log("DRUID_RUNTIME_BAKE_OK")
