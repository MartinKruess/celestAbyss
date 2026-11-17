"""Author a cheap reusable bow, its materials and a separate model review level."""
from pathlib import Path
import json
import unreal

DEST='/Game/Combat/Weapons/Bows/Prototype'
tools=unreal.AssetToolsHelpers.get_asset_tools()
edit=unreal.MaterialEditingLibrary

def material(name,color,roughness):
    m=unreal.load_asset(DEST+'/'+name)
    if not m:m=tools.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    tint=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-400,0)
    tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(*color))
    rough=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-400,180)
    rough.set_editor_property('parameter_name','Roughness');rough.set_editor_property('default_value',roughness)
    edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
    edit.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    if name=='M_BowString':
        glow=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-400,-180)
        glow.set_editor_property('parameter_name','Glow');glow.set_editor_property('default_value',0.)
        mult=edit.create_material_expression(m,unreal.MaterialExpressionMultiply,-120,-90)
        edit.connect_material_expressions(tint,'RGB',mult,'A');edit.connect_material_expressions(glow,'',mult,'B')
        edit.connect_material_property(mult,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    edit.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m,False)
    return m

material('M_BowWood',(.19,.075,.022,1),.62)
material('M_BowLeather',(.035,.014,.007,1),.86)
material('M_BowString',(.025,.018,.012,1),.6)
path=DEST+'/BP_PrototypeBow'
bp=unreal.load_asset(path)
if not bp:
    factory=unreal.BlueprintFactory();factory.set_editor_property('parent_class',unreal.CelestPrototypeBow)
    bp=tools.create_asset('BP_PrototypeBow',DEST,unreal.Blueprint,factory)
unreal.BlueprintEditorLibrary.compile_blueprint(bp);unreal.EditorAssetLibrary.save_loaded_asset(bp,False)

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
level='/Game/Combat/Previews/L_PrototypeBow'
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(level):
    levels.load_level(level)
    for actor in actors.get_all_level_actors():
        if isinstance(actor,(unreal.CelestPrototypeBow,unreal.StaticMeshActor,unreal.DirectionalLight,unreal.SkyLight)):
            actors.destroy_actor(actor)
elif not levels.new_level(level):raise RuntimeError('Cannot create bow review level')
def spawn(cls,loc):return actors.spawn_actor_from_class(cls,unreal.Vector(*loc))
floor=spawn(unreal.StaticMeshActor,(0,0,-2));floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(unreal.Vector(12,12,1))
light=spawn(unreal.DirectionalLight,(0,0,400));light.set_actor_rotation(unreal.Rotator(pitch=-35,yaw=-30),False);light.light_component.set_editor_property('intensity',5.)
sky=spawn(unreal.SkyLight,(0,0,400));sky.light_component.set_editor_property('intensity',1.2)
cls=unreal.EditorAssetLibrary.load_blueprint_class(path)
for y,draw,tint,glow,label in [(-130,0,(.025,.018,.012,1),0,'Normal - neutral'),(0,1,(.06,.35,1,1),5,'Full draw - astral'),(130,.65,(.08,.8,.15,1),3,'Partial draw - green')]:
    bow=spawn(cls,(0,y,95));bow.set_actor_label(label);bow.set_draw_amount(draw);bow.set_string_appearance(unreal.LinearColor(*tint),glow)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
assets=[str(a) for a in unreal.EditorAssetLibrary.list_assets(DEST,True,False)]
out=Path(__file__).resolve().parents[1]/'tmp/prototype-bow-assets.json'
out.write_text(json.dumps({'assets':assets,'level':level,'heightCm':160,'anchors':['Grip_LeftHand','Support_RightHand','String_Top','String_Bottom','String_Pull','Arrow_Rest']},indent=2),encoding='utf-8')
unreal.log('Prototype bow assets and review level saved.')
