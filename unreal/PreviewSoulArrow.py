"""Local visual workshop: crossbow string, soul arrow and timed impact cue.

Flight and impact are authored preview cues. No hit roll, mana, mark or server
state is simulated here; the actual skill still needs dedicated integration.
"""
import time,math,json
from pathlib import Path
import unreal
ROOT=Path(__file__).resolve().parents[1]
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop PIE before authoring the arrow workshop')
previous_view=editor.get_level_viewport_camera_info() if 'L_SoulArrowReview' in editor.get_editor_world().get_path_name() else None
dirty=unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
if any(str(p.get_name())!='/Game/Combat/Previews/L_SoulArrowReview' for p in dirty):raise RuntimeError('Save current map first')
if dirty:unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
for callback in ['_soul_target_review_tick','_soul_arrow_review_tick']:
    handle=getattr(unreal,callback,None)
    if handle:unreal.unregister_slate_post_tick_callback(handle);setattr(unreal,callback,None)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LEVEL='/Game/Combat/Previews/L_SoulArrowReview'
if 'L_SoulArrowReview' in editor.get_editor_world().get_path_name():pass
elif unreal.EditorAssetLibrary.does_asset_exist(LEVEL):levels.load_level(LEVEL)
elif not levels.new_level(LEVEL):raise RuntimeError('Cannot create arrow workshop')
for a in actors.get_all_level_actors():
    if 'SoulArrowReview' in a.tags:actors.destroy_actor(a)
def spawn(cls,pos,label):
    a=actors.spawn_actor_from_class(cls,unreal.Vector(*pos))
    a.set_actor_location(unreal.Vector(*pos),False,False)
    a.tags=['SoulArrowReview'];a.set_actor_label(label);return a
def mesh(pos,path,label,scale):
    a=spawn(unreal.StaticMeshActor,pos,label)
    a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    a.static_mesh_component.set_static_mesh(unreal.load_asset(path))
    a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.set_actor_scale3d(unreal.Vector(*scale));return a
DEST='/Game/Combat/VFX/Souls'
arrow_mat=unreal.load_asset(DEST+'/MI_SoulArrow_Turquoise')
string_mat=unreal.load_asset(DEST+'/MI_SoulString_Turquoise')
crossbow=spawn(unreal.EditorAssetLibrary.load_blueprint_class('/Game/Combat/Weapons/Crossbows/Prototype/BP_PrototypeCrossbow'),(-190,0,134),'Soul crossbow - local visual preview')
crossbow.set_editor_property('loaded',True);crossbow.set_draw_amount(1.)
parts={str(c.get_name()):c for c in crossbow.get_components_by_class(unreal.StaticMeshComponent)}
for name in ['Bowstring','LoadedBolt','BoltHead']:
    if name not in parts:raise RuntimeError('Missing crossbow component '+name)
string_original=parts['Bowstring'].get_material(0)
parts['Bowstring'].set_material(0,string_mat)
for name in ['LoadedBolt','BoltHead']:parts[name].set_material(0,arrow_mat)
arrow=mesh((-190,0,140),'/Game/Combat/Projectiles/Arrow/Atlas/SM_Arrow_Atlas','Soul arrow - preview flight only',(.65,.85,.85))
for slot in range(arrow.static_mesh_component.get_num_materials()):arrow.static_mesh_component.set_material(slot,arrow_mat)
cards=[]
for i in range(2):
    a=mesh((-190,0,140),'/Engine/BasicShapes/Plane','Soul arrow spectral wake '+str(i),(.24,.75,1))
    a.static_mesh_component.set_material(0,unreal.load_asset(DEST+'/MI_SoulEnergy_Turquoise'))
    a.static_mesh_component.set_editor_property('cast_shadow',False);cards.append(a)
target=spawn(unreal.SkeletalMeshActor,(250,0,0),'Target size reference - authored impact cue only')
target.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
target.set_actor_rotation(unreal.Rotator(pitch=0,yaw=90,roll=0),False)
target.skeletal_mesh_component.set_editor_property('disable_post_process_blueprint',True)
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(target.skeletal_mesh_component,idle,0.)
origin,extent=target.get_actor_bounds(False)
marker=mesh((250,0,origin.z+extent.z+15+45*.5*.98),'/Engine/BasicShapes/Plane','Five second marker - preview impact cue',(.45,.45,1))
marker.static_mesh_component.set_material(0,unreal.load_asset(DEST+'/MI_SoulMarker_Turquoise'))
marker.static_mesh_component.set_editor_property('cast_shadow',False)
floor=mesh((0,0,-1),'/Engine/BasicShapes/Plane','Workshop floor',(15,10,1))
for yaw,intensity,priority in [(-35,4,1),(140,1.5,0)]:
    a=spawn(unreal.DirectionalLight,(0,0,500),'Workshop light')
    a.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=yaw,roll=0),False)
    a.light_component.set_editor_property('intensity',intensity)
    a.light_component.set_editor_property('forward_shading_priority',priority)
world=editor.get_editor_world()
world_path=world.get_path_name()
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Translucency 1','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(world,cmd)
world=None  # Do not pin an editor UWorld in a persistent Python callback.
camera=unreal.Vector(-25,590,260);look=unreal.Vector(20,0,125)
view=unreal.MathLibrary.find_look_at_rotation(camera,look)
editor.set_level_viewport_camera_info(camera,view)
if previous_view:editor.set_level_viewport_camera_info(*previous_view)
actors.clear_actor_selection_set()
state={'time':0.,'loaded':True,'cycles':0,'last':time.monotonic()}
unreal._soul_arrow_review_state=state
CHARGE=.65;FLIGHT=.45;IMPACT=CHARGE+FLIGHT;PERIOD=IMPACT+6.3
def tick(delta):
    if not unreal.SystemLibrary.is_valid(crossbow) or editor.get_editor_world().get_path_name()!=world_path:
        unreal.unregister_slate_post_tick_callback(unreal._soul_arrow_review_tick)
        unreal._soul_arrow_review_tick=None;return
    now=time.monotonic();state['time']+=min(now-state['last'],.1);state['last']=now
    age=state.get('freeze',state['time']%PERIOD);loaded=age<CHARGE
    if loaded!=state['loaded']:
        crossbow.set_editor_property('loaded',loaded);crossbow.set_draw_amount(1. if loaded else 0.)
        state['loaded']=loaded
    parts['Bowstring'].set_material(0,string_mat if age<CHARGE+.12 else string_original)
    for name in ['LoadedBolt','BoltHead']:parts[name].set_material(0,arrow_mat)
    flying=CHARGE<=age<IMPACT
    arrow.set_is_temporarily_hidden_in_editor(not flying)
    progress=max(0.,min(1.,(age-CHARGE)/FLIGHT))
    tip=-139+(250+139)*progress
    arrow.set_actor_location(unreal.Vector(tip-52,0,140),False,False)
    for i,a in enumerate(cards):
        a.set_is_temporarily_hidden_in_editor(not flying)
        a.set_actor_location(unreal.Vector(tip-48,0,140),False,False)
        spin=i*math.pi/2+state['time']*.9
        across=unreal.Vector(0,math.cos(spin),math.sin(spin))
        a.set_actor_rotation(unreal.MathLibrary.make_rot_from_xy(across,unreal.Vector(1,0,0)),False)
    marker.set_is_temporarily_hidden_in_editor(not IMPACT<=age<IMPACT+5.)
    _,view=editor.get_level_viewport_camera_info()
    marker.set_actor_rotation(unreal.MathLibrary.make_rot_from_xy(unreal.MathLibrary.get_right_vector(view)*-1,unreal.MathLibrary.get_up_vector(view)),False)
tick(0)
levels.save_current_level()
unreal._soul_arrow_review_tick=unreal.register_slate_post_tick_callback(tick)
unreal._soul_arrow_review_tick_fn=tick
(ROOT/'tmp/soul-arrow-preview.json').write_text(json.dumps({'level':LEVEL,'chargeSeconds':CHARGE,'flightSeconds':FLIGHT,'markSeconds':5,'clearanceCm':15,'editorOnly':True,'serverHitEvaluation':False,'crossbowString':'Bowstring instanced cylinders','bowString':'UpperString / LowerString static cylinders','sharedSpectralMaterial':'M_SpectralSurface'},indent=2))
unreal.log('SOUL_ARROW_REVIEW_READY - cosmetic editor workshop, no server skill activation')
