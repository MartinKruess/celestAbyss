"""Isolated editor-only self-buff loop, including a provisional rising ring.

No skill bindings. Ring colour is a review placeholder, not a class assignment.
"""
import math
import time
from pathlib import Path
import unreal

editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():
    raise RuntimeError('Stop PIE before opening the self-buff review.')
animation = unreal.load_asset('/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft')
if not animation:
    raise RuntimeError('Build the self-buff draft first.')
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).close_all_editors_for_asset(animation)
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not level.new_level('/Game/Combat/Previews/L_SelfBuff_Review_'+str(time.time_ns())):
    raise RuntimeError('Could not create separate review level.')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world = editor.get_editor_world()
floor = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0,0,-1))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(8,8,1))
floor.set_actor_label('Self buff review floor')
light = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0,0,400))
light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=-30,roll=0),False)
light.light_component.set_editor_property('intensity',4.)
sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0,0,400))
sky.light_component.set_editor_property('intensity',.7)
sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
character = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0,0,0))
character.set_actor_label('Self buff draft - editor preview only')
component = character.skeletal_mesh_component
component.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
component.set_animation(animation)
component.set_update_animation_in_editor(True)
component.play(False)
component.set_play_rate(0.)

material_path = '/Game/Combat/Animations/Prototypes/M_SelfBuffRing_Draft'
material = unreal.load_asset(material_path)
if not material:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_SelfBuffRing_Draft',
        '/Game/Combat/Animations/Prototypes',unreal.Material,unreal.MaterialFactoryNew())
    material.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    edit = unreal.MaterialEditingLibrary
    tint = edit.create_material_expression(material,unreal.MaterialExpressionVectorParameter,-400,0)
    tint.set_editor_property('parameter_name','Tint')
    tint.set_editor_property('default_value',unreal.LinearColor(.25,.65,1.,1.))
    opacity = edit.create_material_expression(material,unreal.MaterialExpressionScalarParameter,-400,150)
    opacity.set_editor_property('parameter_name','Opacity')
    opacity.set_editor_property('default_value',.3)
    edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material,False)
ring = []
cylinder = unreal.load_asset('/Engine/BasicShapes/Cylinder')
for i in range(64):
    angle = 2*math.pi*i/64
    a = actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,0))
    a.set_actor_label('Self buff ring segment %02d'%i)
    c = a.static_mesh_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_static_mesh(cylinder)
    c.set_material(0,material)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_cast_shadow(False)
    # Cylinder's Z axis follows the horizontal tangent.
    tangent = unreal.Vector(-math.sin(angle),math.cos(angle),0)
    a.set_actor_rotation(unreal.MathLibrary.make_rot_from_z(tangent),False)
    a.set_actor_scale3d(unreal.Vector(.012,.012,2*42*math.sin(math.pi/64)/100*1.08))
    dynamic = c.create_dynamic_material_instance(0)
    ring.append((a,dynamic,angle))

sample = unreal.AnimPoseExtensions.get_anim_pose_at_time(animation,0.,unreal.AnimPoseEvaluationOptions())
space = unreal.AnimPoseSpaces.WORLD
pr = unreal.AnimPoseExtensions.get_bone_pose(sample,'upperarm_r',space).translation
pl = unreal.AnimPoseExtensions.get_bone_pose(sample,'upperarm_l',space).translation
rx,ry = pr.x-pl.x,pr.y-pl.y
norm = math.hypot(rx,ry)
right = unreal.Vector(rx/norm,ry/norm,0)
forward = unreal.Vector(right.y,-right.x,0)
views = [('front',forward*340+unreal.Vector(0,0,120)),
         ('side',right*340+unreal.Vector(0,0,120)),
         ('top',forward*15+unreal.Vector(0,0,430))]
def camera(index):
    location = views[index][1]
    rotation = unreal.MathLibrary.find_look_at_rotation(location,unreal.Vector(0,0,95))
    editor.set_level_viewport_camera_info(location,rotation)
camera(0)
actors.clear_actor_selection_set()
for command in ['r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(world,command)

unreal._celest_self_buff = {'phase':0.,'speed':1.,'freeze':None,'view':0}
def tick(delta):
    state = unreal._celest_self_buff
    state['phase'] = (state['phase']+min(delta,.05)*state['speed'])%1.65
    t = state['phase'] if state['freeze'] is None else state['freeze']
    component.set_position(min(t,1.),False)
    p = max(0.,min(1.,(t-.16)/.48))
    alpha = math.sin(math.pi*p)*.32 if .16<t<.64 else 0.
    for a,dynamic,angle in ring:
        a.set_actor_location(unreal.Vector(42*math.cos(angle),42*math.sin(angle),3+94*p),False,False)
        dynamic.set_scalar_parameter_value('Opacity',alpha)
    if state['view'] != getattr(tick,'last_view',-1):
        camera(state['view'])
        tick.last_view = state['view']
unreal._celest_self_buff_tick = unreal.register_slate_post_tick_callback(tick)
unreal.log('[CelestSelfBuff] Review loop ready: 1.0 seconds plus .65 seconds idle. Scope: self buffs only.')
