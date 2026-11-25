"""Bake the reviewed Skill 29 geometry and shading for runtime static-mesh components."""
from pathlib import Path
import sys
import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CrystalLancePreview import CrystalLancePreview
from IceLanceFacetMaterials import depth_ice, mark_creases

DEST = "/Game/Combat/VFX/CrystalLance"
assert Path(u.Paths.project_dir()).resolve() == Path(__file__).resolve().parent / "FrontendApiHost"
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
preview = CrystalLancePreview(actors, u.Vector())
preview.update(2.)
main = preview.crystals[0][0].get_dynamic_mesh_component()
mark_creases(main.get_dynamic_mesh(), *preview.main_geometry)
main_mat = depth_ice(9, main=True)
side_mat = depth_ice(5, own_surface=True)
parts = [(f"Shard{i}", a, main_mat if i == 0 else side_mat)
         for i, (a, _) in enumerate(preview.crystals)]
for name, actor in (("Ferns", preview.bed.veins), ("Bed", preview.bed.base)):
    parts.append((name, actor, actor.get_dynamic_mesh_component().get_material(0).get_editor_property("parent")))
library = u.EditorAssetLibrary
for name, actor, source in parts:
    mat_path = f"{DEST}/{source.get_name()}"
    mat = library.load_asset(mat_path) if library.does_asset_exist(mat_path) else library.duplicate_asset(source.get_path_name(), mat_path)
    assert mat and library.save_loaded_asset(mat, False)
    mesh = actor.get_dynamic_mesh_component().get_dynamic_mesh()
    if name == "Ferns":
        u.GeometryScript_UVs.set_num_uv_sets(mesh, 1)
        u.GeometryScript_UVs.set_mesh_u_vs_from_planar_projection(mesh, 0, u.Transform(), u.GeometryScriptMeshSelection())
    path = f"{DEST}/SM_{name}"
    if library.does_asset_exist(path):
        asset = library.load_asset(path)
    else:
        options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
        options.enable_collision = False
        asset, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, options)
        assert result == u.GeometryScriptOutcomePins.SUCCESS
    # Preserve the hand-authored crease distances in UV1.
    copy = u.GeometryScriptCopyMeshToAssetOptions()
    copy.generate_lightmap_u_vs = u.GeometryScriptGenerateLightmapUVOptions.DO_NOT_GENERATE_LIGHTMAP_U_VS
    _, result = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(mesh, asset, copy, u.GeometryScriptMeshWriteLOD())
    assert result == u.GeometryScriptOutcomePins.SUCCESS
    asset.set_material(0, mat)
    assert library.save_loaded_asset(asset, False)
u.log("Baked 10 reviewed crystal lance meshes")
