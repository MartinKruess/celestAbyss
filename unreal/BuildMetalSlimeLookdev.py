"""Update only the metal specimens on the saved comparison board. No runtime changes."""
from pathlib import Path
import json, runpy
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
DEST='/Game/Creatures/Slimes/Lookdev/Metal'
MAP='/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev'
E=u.MaterialEditingLibrary; A=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'End gameplay first'
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), 'Save current map first'
assert levels.load_level(MAP)

def asset(name,cls,factory):
    return u.load_asset(DEST+'/'+name) or tools.create_asset(name,DEST,cls,factory)
def node(m,kind,**props):
    result=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind))
    for k,v in props.items():result.set_editor_property(k,v)
    return result
def wire(a,b,pin,out=''):
    assert E.connect_material_expressions(a,out,b,pin),pin
def param(m,name,value):return node(m,'ScalarParameter',parameter_name=name,default_value=value)
def output(n,pin):assert E.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+pin))
def clear(m):
    for e in list(E.get_material_expressions(m)):E.delete_material_expression(m,e)
    assert E.get_num_material_expressions(m)==0
def inputs(names):
    result=[]
    for name in names:
        entry=u.CustomInput();entry.set_editor_property('input_name',name);result.append(entry)
    return result

steel=asset('M_MetalSlime_Review',u.Material,u.MaterialFactoryNew());clear(steel)
steel.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
steel.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
steel.set_editor_property('two_sided',False)
world=node(steel,'WorldPosition');origin=node(steel,'VectorParameter',parameter_name='BodyOrigin',default_value=u.LinearColor(0,0,0,1))
p=node(steel,'Subtract');wire(world,p,'A');wire(origin,p,'B','RGB')
clock=node(steel,'Time')
motion=node(steel,'Custom',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
motion.set_editor_property('inputs',inputs(['P','T']))
motion.set_editor_property('code','''
float a=smoothstep(0.,12.,P.z);
return a*float3(.65*sin(T*.85+P.z*.035)+.18*sin(T*1.27+P.y*.025),
               .48*sin(T*.73+P.x*.03), .32*sin(T*.94+P.x*.025+P.y*.02));
''')
wire(p,motion,'P');wire(clock,motion,'T');output(motion,'WORLD_POSITION_OFFSET')
color=node(steel,'VectorParameter',parameter_name='SteelColor',default_value=u.LinearColor(.32,.36,.40,1))
assert E.connect_material_property(color,'RGB',u.MaterialProperty.MP_BASE_COLOR)
output(param(steel,'Metallic',1.),'METALLIC');output(param(steel,'Specular',.5),'SPECULAR')
rough=node(steel,'Custom',output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
rough.set_editor_property('inputs',inputs(['P','R']))
rough.set_editor_property('code','return clamp(R+.006*sin(P.x*.09+P.z*.07),.14,.65);')
wire(p,rough,'P');wire(param(steel,'Roughness',.38),rough,'R');output(rough,'ROUGHNESS')
E.recompile_material(steel);assert A.save_loaded_asset(steel,False)

def material(name,xyz,roughness,color=(.32,.36,.40),metallic=1.):
    mi=asset(name,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    E.set_material_instance_parent(mi,steel)
    for key,value in [('Roughness',roughness),('Metallic',metallic)]:E.set_material_instance_scalar_parameter_value(mi,key,value)
    for key,value in [('BodyOrigin',xyz),('SteelColor',color)]:
        E.set_material_instance_vector_parameter_value(mi,key,u.LinearColor(*value,1))
    E.update_material_instance(mi);assert A.save_loaded_asset(mi,False)
    assert abs(E.get_material_instance_scalar_parameter_value(mi,'Roughness')-roughness)<1e-5
    return mi

plate_facts=runpy.run_path(str(ROOT/'unreal/GenerateMetalSlimePlates.py'))['generate']()
options=u.FbxImportUI();options.automated_import_should_detect_type=False
options.import_as_skeletal=False;options.import_mesh=True
options.import_animations=options.import_materials=options.import_textures=False
options.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes=True
options.static_mesh_import_data.auto_generate_collision=False
options.static_mesh_import_data.normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
task=u.AssetImportTask()
task.filename=str(ROOT/'unreal/ArtSource/Creatures/Slime/Metal/SM_Metal_HeadScutes.obj')
task.destination_path=DEST;task.destination_name='SM_Metal_HeadScutes'
task.automated=task.save=task.replace_existing=True
task.options=options;task.factory=u.FbxFactory()
tools.import_asset_tasks([task]);plates=u.load_asset(DEST+'/SM_Metal_HeadScutes');assert plates

all_actors=actors.get_all_level_actors()
neutral=next(a for a in all_actors if a.get_actor_label() in ['Slime Lookdev Main Eisen - Farbreferenz','Slime Lookdev Main Metall - Ruheform'])
# Re-running changes only this owned draft's auxiliary actors.
for a in all_actors:
    if a.get_actor_label().startswith('Metal Review '):actors.destroy_actor(a)
neutral.set_actor_label('Slime Lookdev Main Metall - Ruheform')
for a in actors.get_all_level_actors():
    if a.get_actor_label()=='Slime Lookdev Main Beeren - Farbreferenz':a.set_actor_location(u.Vector(-425,150,0),False,False)
    if a.get_actor_label()=='Slime Lookdev Label Beeren - Farbreferenz':a.set_actor_location(u.Vector(-425,94,2),False,False)

def mesh(label,model,mi,xyz,scale=(1,1,1),yaw=0.):
    a=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*xyz),u.Rotator(yaw=yaw))
    a.set_actor_label('Metal Review '+label)
    c=a.static_mesh_component;c.set_mobility(u.ComponentMobility.MOVABLE)
    assert c.set_static_mesh(model);c.set_material(0,mi)
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION);c.set_editor_property('bounds_scale',1.)
    a.set_actor_scale3d(u.Vector(*scale))
    return a

bodymesh=u.load_asset('/Game/Creatures/Slimes/Prototype/SM_Slime_Body')
sphere=u.load_asset('/Engine/BasicShapes/Sphere')
reports=[]
for label,xyz,combat in [('Ruhe',(-85,150,0),False),('Kampf',(-255,150,0),True)]:
    bodymi=material('MI_Metal_'+label,xyz,.30 if combat else .46)
    eye=material('MI_Metal_Eye_'+label,xyz,.23,(.008,.018,.027),0.)
    iris=material('MI_Metal_Iris_'+label,xyz,.26,(.09,.30,.38),0.)
    if not combat:
        body=neutral;body.set_actor_location(u.Vector(*xyz),False,False)
        body.set_actor_rotation(u.Rotator(yaw=-90),False)
        body.set_actor_scale3d(u.Vector(1.06,1.06,.82))
        body.static_mesh_component.set_material(0,bodymi)
    else:
        body=mesh('Kampfform',bodymesh,bodymi,xyz,(1.06,1.06,.86),-90)
        mesh('Kopfplatten',plates,bodymi,xyz,(1.06,1.06,.86),-90)
    # Two small eyes, seated partly in the front surface; no mouth.
    for side in [-1,1]:
        x,y,z=xyz[0]+side*17,xyz[1]-55,xyz[2]+31
        mesh(label+' Auge '+str(side),sphere,eye,(x,y,z),(.095,.045,.115))
        mesh(label+' Iris '+str(side),sphere,iris,(x,y-1.9,z),(.034,.012,.057))
    reports.append({'form':label,'position':xyz,'eyes':2,'roughness':.30 if combat else .46,'plates':4 if combat else 0})
    if not combat:continue
    text=actors.spawn_actor_from_class(u.TextRenderActor,u.Vector(xyz[0],xyz[1]-70,2),u.Rotator(yaw=-90))
    text.set_actor_label('Metal Review Label '+label)
    text.text_render.set_text('Metall / '+('Kampfform - Entwurf' if combat else 'Ruheform'))
    text.text_render.set_world_size(12)
    text.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)

oldlabel=next((a for a in actors.get_all_level_actors() if a.get_actor_label()=='Slime Lookdev Label Eisen - Farbreferenz'),None)
if oldlabel:oldlabel.text_render.set_text('Metall - Ruheform')
assert levels.save_current_level()
eye=u.Vector(-170,-125,150)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(-170,150,32)))
levels.editor_set_game_view(True);actors.clear_actor_selection_set()
report={'map':MAP,'forms':reports,'headMesh':plate_facts,'substrate':u.SystemLibrary.get_console_variable_int_value('r.Substrate'),
        'materialStats':str(E.get_statistics(steel)),'runtimeBound':False,'designApproved':False,
        'motion':'slow bounded world-space WPO shared by body, eyes and head scutes; grounded base',
        'assets':[str(p) for p in A.list_assets(DEST,True,False)]}
out=ROOT/'output/slime-metal-lookdev';out.mkdir(parents=True,exist_ok=True)
(out/'build.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('METAL_SLIME_LOOKDEV_SAVED '+json.dumps(report))
