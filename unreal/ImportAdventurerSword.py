"""Import separate adventurer greatsword draft into the isolated asset workspace."""
import unreal,json
from pathlib import Path
root=Path('D:/Projects/celestAbyss');dest='/Game/Combat/Weapons/Adventurer/Draft'
assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
tools=unreal.AssetToolsHelpers.get_asset_tools();edit=unreal.MaterialEditingLibrary
materials={}
for name,color,rough,metal in [('Steel',(.24,.28,.33),.32,.9),('Trim',(.20,.16,.10),.4,.8),('Leather',(.035,.022,.018),.82,0),('Panel',(.018,.028,.045),.44,.7),('Black',(.008,.009,.012),.6,.4)]:
 m=tools.create_asset('M_Adventurer'+name,dest,unreal.Material,unreal.MaterialFactoryNew());assert m
 m.set_editor_property('two_sided',True)
 c=edit.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-250,0);c.set_editor_property('constant',unreal.LinearColor(*color,1));edit.connect_material_property(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
 for prop,value in [(unreal.MaterialProperty.MP_ROUGHNESS,rough),(unreal.MaterialProperty.MP_METALLIC,metal)]:
  c=edit.create_material_expression(m,unreal.MaterialExpressionConstant,-250,150);c.set_editor_property('r',value);edit.connect_material_property(c,'',prop)
 edit.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m,False);materials[name]=m
report=[]
for name in ['SM_AdventurerGreatsword']:
 o=unreal.FbxImportUI();o.automated_import_should_detect_type=False;o.import_as_skeletal=False;o.import_mesh=True;o.import_animations=False;o.import_materials=False;o.import_textures=False;o.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
 o.static_mesh_import_data.combine_meshes=True;o.static_mesh_import_data.auto_generate_collision=False
 t=unreal.AssetImportTask();t.filename=str(root/'unreal/ArtSource/Weapons/Adventurer20261106'/(name+'.obj'));t.destination_path=dest;t.destination_name=name;t.automated=True;t.save=True;t.options=o;t.factory=unreal.FbxFactory();tools.import_asset_tasks([t])
 mesh=unreal.load_asset(dest+'/'+name);assert isinstance(mesh,unreal.StaticMesh),(name,t.imported_object_paths)
 slots=[]
 for i,slot in enumerate(mesh.get_editor_property('static_materials')):
  label=str(slot.get_editor_property('imported_material_slot_name'));slots.append(label)
  key=next((k for k in materials if k.lower() in label.lower()),'Steel');mesh.set_material(i,materials[key])
 unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
 box=mesh.get_bounds();report.append(dict(asset=mesh.get_path_name(),slots=slots,origin=list(box.origin.to_tuple()),extent=list(box.box_extent.to_tuple())))
(root/'unreal/ArtSource/Weapons/Adventurer20261106/manifest.json').write_text(json.dumps(report,indent=2))
unreal.SystemLibrary.quit_editor()
