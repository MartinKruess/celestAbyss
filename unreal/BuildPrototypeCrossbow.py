"""Create a reusable dummy crossbow and a separate review scene; no character changes."""
from pathlib import Path
import json
import unreal

DEST='/Game/Combat/Weapons/Crossbows/Prototype'
LEVEL='/Game/Combat/Previews/L_PrototypeCrossbow'
tools=unreal.AssetToolsHelpers.get_asset_tools()
edit=unreal.MaterialEditingLibrary

def material(name,color,roughness,metallic=0):
    asset=unreal.load_asset(DEST+'/'+name)
    if not asset:asset=tools.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    edit.delete_all_material_expressions(asset)
    tint=edit.create_material_expression(asset,unreal.MaterialExpressionConstant3Vector,-300,0)
    tint.set_editor_property('constant',unreal.LinearColor(*color))
    edit.connect_material_property(tint,'',unreal.MaterialProperty.MP_BASE_COLOR)
    for parameter,value,y in [(unreal.MaterialProperty.MP_ROUGHNESS,roughness,140),(unreal.MaterialProperty.MP_METALLIC,metallic,260)]:
        scalar=edit.create_material_expression(asset,unreal.MaterialExpressionConstant,-300,y)
        scalar.set_editor_property('r',value);edit.connect_material_property(scalar,'',parameter)
    asset.set_editor_property('used_with_instanced_static_meshes',True)
    edit.recompile_material(asset);unreal.EditorAssetLibrary.save_loaded_asset(asset,False)

material('M_CrossbowWood',(.24,.095,.032,1),.68)
material('M_CrossbowMetal',(.19,.22,.25,1),.38,.75)
material('M_CrossbowString',(.055,.035,.018,1),.8)
material('M_CrossbowBolt',(.38,.23,.09,1),.65)
path=DEST+'/BP_PrototypeCrossbow'
bp=unreal.load_asset(path)
if not bp:
    factory=unreal.BlueprintFactory();factory.set_editor_property('parent_class',unreal.CelestPrototypeCrossbow)
    bp=tools.create_asset('BP_PrototypeCrossbow',DEST,unreal.Blueprint,factory)
unreal.BlueprintEditorLibrary.compile_blueprint(bp);unreal.EditorAssetLibrary.save_loaded_asset(bp,False)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):levels.load_level(LEVEL)
elif not levels.new_level(LEVEL):raise RuntimeError('Could not create crossbow review')
# Only replace actors authored by this builder when regenerating the scene.
for actor in actors.get_all_level_actors():
    if 'CrossbowReview' in actor.tags:actors.destroy_actor(actor)
def spawn(cls,location,label):
    actor=actors.spawn_actor_from_class(cls,unreal.Vector(*location));actor.tags=['CrossbowReview'];actor.set_actor_label(label);return actor
floor=spawn(unreal.StaticMeshActor,(0,0,-2),'Review floor')
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(unreal.Vector(10,10,1))
light=spawn(unreal.DirectionalLight,(0,0,400),'Key light');light.set_actor_rotation(unreal.Rotator(pitch=-45,yaw=-35),False);light.light_component.set_editor_property('intensity',5)
sky=spawn(unreal.SkyLight,(0,0,400),'Fill light');sky.light_component.set_editor_property('intensity',1.5)
cls=unreal.EditorAssetLibrary.load_blueprint_class(path)
entries=[]
for y,draw,loaded,label in [(-70,1,True,'Crossbow - cocked with bolt'),(80,0,False,'Crossbow - released without bolt')]:
    crossbow=spawn(cls,(0,y,100),label);crossbow.set_editor_property('loaded',loaded);crossbow.set_draw_amount(draw)
    anchors={}
    for name in ['grip_right','support_left','shoulder','bolt_rest','muzzle','string_catch']:
        value=getattr(crossbow,name).get_editor_property('relative_location');anchors[name]=[value.x,value.y,value.z]
    assert anchors['grip_right'][0]<anchors['support_left'][0]<anchors['muzzle'][0]
    entries.append({'label':label,'draw':draw,'loaded':loaded,'anchors':anchors})
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
editor.set_level_viewport_camera_info(unreal.Vector(170,-240,230),unreal.Rotator(pitch=-24,yaw=125))
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
assets=[str(a) for a in unreal.EditorAssetLibrary.list_assets(DEST,True,False)]
(Path(__file__).resolve().parents[1]/'tmp/prototype-crossbow-assets.json').write_text(json.dumps({'assets':assets,'level':LEVEL,'forwardAxis':'+X','stockLengthCm':78,'overallLengthCm':100,'limbWidthCm':76,'entries':entries},indent=2),encoding='utf-8')
unreal.log('CROSSBOW_REVIEW_READY '+LEVEL)
