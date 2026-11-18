"""Blue jelly with real drifting air inclusions on the existing comparison board."""
import json,time
from pathlib import Path
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
DEST='/Game/Creatures/Slimes/Lookdev/Water'
OUT=ROOT/'output/slime-water-lookdev';OUT.mkdir(parents=True,exist_ok=True)
E=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world()
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
body=next(a for a in actors if a.get_actor_label()=='Slime Lookdev Main Beeren - Farbreferenz')
def duplicate(source,name):
    return u.load_asset(DEST+'/'+name) or A.duplicate_asset(source,DEST+'/'+name)
shell=duplicate('/Game/Creatures/Slimes/Poison/M_Slime_Poison','M_WaterShell_Review')
air=duplicate('/Game/Creatures/Slimes/Poison/M_Poison_Air','M_WaterAir_Review')
assert shell and air
colors=[e for e in E.get_material_expressions(air) if isinstance(e,u.MaterialExpressionConstant3Vector)]
assert len(colors)==1
colors[0].set_editor_property('constant',u.LinearColor(.25,.54,.82,1))
for expression in E.get_material_expressions(air):
    if isinstance(expression,u.MaterialExpressionScalarParameter) and str(expression.get_editor_property('parameter_name'))=='InnerLight':
        expression.set_editor_property('default_value',.20)
for m in [shell,air]:E.recompile_material(m);assert A.save_loaded_asset(m,False)
tools=u.AssetToolsHelpers.get_asset_tools()
mi=u.load_asset(DEST+'/MI_WaterSlime_Review') or tools.create_asset('MI_WaterSlime_Review',DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
E.set_material_instance_parent(mi,shell)
original=u.load_asset('/Game/Creatures/Slimes/Lookdev/MI_Review_Berry')
blue=E.get_material_instance_vector_parameter_value(original,'JellyColor')
E.set_material_instance_vector_parameter_value(mi,'ReviewColor',blue)
actual=E.get_material_instance_vector_parameter_value(mi,'ReviewColor')
assert max(abs(a-b) for a,b in zip((actual.r,actual.g,actual.b),(blue.r,blue.g,blue.b)))<1e-5
for key,value in [('PoisonProgress',0.),('PoisonTransmission',0.),('FinalForm',0.),
                  ('CenterOpacity',.50),('RimOpacity',.86),('InnerLight',.30),('Roughness',.16),('WobbleCm',.9)]:
    E.set_material_instance_scalar_parameter_value(mi,key,value)
    assert abs(E.get_material_instance_scalar_parameter_value(mi,key)-value)<1e-5
E.update_material_instance(mi);assert A.save_loaded_asset(mi,False)
component=body.static_mesh_component
component.set_material(0,mi);component.set_editor_property('translucency_sort_priority',1)
inclusions=body.get_components_by_class(u.InstancedStaticMeshComponent)
assert len(inclusions)<=1
if inclusions: bubbles=inclusions[0];bubbles.clear_instances()
else:
    subsystem=u.get_engine_subsystem(u.SubobjectDataSubsystem)
    handles=subsystem.k2_gather_subobject_data_for_instance(body)
    subsystem.add_new_subobject(u.AddNewSubobjectParams(parent_handle=handles[0],new_class=u.InstancedStaticMeshComponent,blueprint_context=None))
    bubbles=body.get_components_by_class(u.InstancedStaticMeshComponent)[0]
bubbles.set_mobility(u.ComponentMobility.MOVABLE)
sphere=u.load_asset('/Engine/BasicShapes/Sphere')
bubbles.set_static_mesh(sphere)
assert bubbles.get_editor_property('static_mesh')==sphere
bubbles.set_material(0,air);bubbles.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
bubbles.set_editor_property('cast_shadow',False);bubbles.set_editor_property('bounds_scale',1.3)
bubbles.set_relative_transform(u.Transform(),False,False)
layout=json.loads((ROOT/'unreal/ArtSource/Creatures/Slime/poison-inclusions.json').read_text())['air']
bubbles.add_instances([u.Transform(location=u.Vector(*p[:3]),scale=u.Vector(*(r/50. for r in p[3:]))) for p in layout],False,False)
assert bubbles.get_instance_count()==30
label=next(a for a in actors if a.get_actor_label()=='Slime Lookdev Label Beeren - Farbreferenz')
label.text_render.set_text('Beeren / Wasser - Entwurf')
assert levels.save_current_level()
report={'map':'/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev','airBubbles':30,'pigments':0,
        'blueTint':[blue.r,blue.g,blue.b],'originalExteriorShape':True,'finalForm':0,
        'bodyPosition':list(body.get_actor_location().to_tuple()),'bodyScale':list(body.get_actor_scale3d().to_tuple()),
        'runtimeBound':False,'designApproved':False,'materialStats':str(E.get_statistics(shell)),
        'airStats':str(E.get_statistics(air)),'substrate':u.SystemLibrary.get_console_variable_int_value('r.Substrate')}
(OUT/'build.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('WATER_SLIME_LOOKDEV_SAVED')
eye=u.Vector(-425,-15,100);aim=u.Vector(-425,150,37)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,aim))
levels.editor_set_game_view(True)
u.get_editor_subsystem(u.EditorActorSubsystem).clear_actor_selection_set()
if '-CaptureWaterSlime' in u.SystemLibrary.get_command_line():
    state={'at':time.monotonic(),'shot':False,'busy':False}
    def tick(delta):
        if state['busy']:return
        state['busy']=True
        try:
            if not state['shot'] and time.monotonic()-state['at']>6:
                state['shot']=True
                state['requested']=time.time()
                u.AutomationLibrary.take_high_res_screenshot(1400,1000,str(OUT/'01-water.png'))
            elif state['shot'] and (OUT/'01-water.png').exists() and (OUT/'01-water.png').stat().st_mtime>=state['requested']:
                u.unregister_slate_post_tick_callback(u._water_capture_tick)
                u.SystemLibrary.quit_editor()
        finally:state['busy']=False
    u._water_capture_tick=u.register_slate_post_tick_callback(tick)
