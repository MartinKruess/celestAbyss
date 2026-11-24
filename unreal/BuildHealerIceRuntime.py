"""Bake the approved Healer ice meshes and materials for the game plugin."""

from pathlib import Path
import random
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from HealerIceReviewMaterials import ice, water
from WaterSpherePreview import build_fragment_mesh, build_sphere_mesh


DIRECTORY = "/Game/Combat/VFX/HealerIce"


def save(asset):
    assert asset and u.EditorAssetLibrary.save_loaded_asset(asset, False)
    return asset


def static_mesh(name, build, material):
    path = f"{DIRECTORY}/{name}"
    if u.EditorAssetLibrary.does_asset_exist(path):
        return u.load_asset(path)
    mesh = u.DynamicMesh()
    build(mesh)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.set_editor_property("enable_collision", False)
    options.set_editor_property("enable_recompute_tangents", True)
    asset, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, options)
    assert asset and outcome == u.GeometryScriptOutcomePins.SUCCESS, path
    asset.set_material(0, material)
    return save(asset)


crystal = save(ice("M_WaterSphere_Crystal", 3, 7, .27, .14, opacity=(.89, .96), directory=DIRECTORY))
shard = ice("M_WaterSphere_Shards", 7, 3, .08, .18, directory=DIRECTORY)
u.MaterialEditingLibrary.set_material_usage(shard, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
save(shard)
save(ice("M_IceLance_Pack", 9, 3, .08, .10, cut=True, directory=DIRECTORY))
save(water("M_WaterSphere_Liquid", DIRECTORY))
static_mesh("SM_WaterSphere_Crystal", build_sphere_mesh, crystal)
for index in range(4):
    static_mesh(f"SM_WaterSphere_Shard{index}",
                lambda mesh: build_fragment_mesh(mesh, random.Random(168 + index), 10.), shard)
u.log("Healer ice runtime assets saved.")
