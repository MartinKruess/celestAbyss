"""Render both recipient VFX drafts, preserving all character animation assets.

Run in the isolated host with -ExecutePythonScript; -CelestHealingLoop keeps
the review open. No active character, server connection or gameplay is used.
"""
import time,json,math
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
out=root/'tmp/healing-visuals-v3';out.mkdir(exist_ok=True)
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
exec(compile((root/'unreal/BuildHealingMaterials.py').read_text(),str(root/'unreal/BuildHealingMaterials.py'),'exec'))
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem);assert not editor.get_game_world()
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.new_level('/Game/Combat/Previews/L_HealingRecipient_DraftReview_'+str(time.time_ns()))
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world=editor.get_editor_world()
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,-1))
floor.set_actor_location(unreal.Vector(0,0,-1),False,False)
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(unreal.Vector(12,12,1))
for yaw,intensity in [(-35,3),(140,1.5)]:
    light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,500))
    light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=yaw),False);light.light_component.set_editor_property('intensity',intensity)
character=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector(0,0,0))
character.set_actor_location(unreal.Vector(0,0,0),False,False)
character.set_actor_label('Unchanged recipient - healing VFX draft')
mesh=character.skeletal_mesh_component
mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
clip=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft')
mesh.set_editor_property('disable_post_process_blueprint',True);mesh.set_update_animation_in_editor(True)
mesh.set_editor_property('visibility_based_anim_tick_option',unreal.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0.)
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0,unreal.AnimPoseEvaluationOptions())
pr=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_r',unreal.AnimPoseSpaces.WORLD).translation
pl=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_l',unreal.AnimPoseSpaces.WORLD).translation
right=unreal.Vector(pr.x-pl.x,pr.y-pl.y,0).normal();forward=unreal.Vector(right.y,-right.x,0)
center=unreal.Vector(0,0,106)
cameras=[forward*230-right*65+unreal.Vector(0,0,145),right*230+unreal.Vector(0,0,140),forward*2+unreal.Vector(0,0,330)]
cls=unreal.load_class(None,'/Script/CelestFrontendApi.CelestHealingVisual')
effects=[]
for style in range(4):
    fx=actors.spawn_actor_from_class(cls,unreal.Vector(0,0,0));fx.set_actor_label(['Healing draft','Divine healing draft','Aurora Kiss draft','Recovery draft'][style]);fx.start(character,style,15.)
    effects.append(fx)
title=actors.spawn_actor_from_class(unreal.TextRenderActor,unreal.Vector(0,0,236))
title.set_actor_location(unreal.Vector(0,0,236),False,False)
title.text_render.set_world_size(9);title.text_render.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
actors.clear_actor_selection_set()
for cmd in ['r.EyeAdaptationQuality 0','r.ScreenPercentage 100','ShowFlag.Billboard 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0','r.BloomQuality 5']:
    unreal.SystemLibrary.execute_console_command(world,cmd)
shots=[]
for style,label,ages in [(0,'healing',[i*.04 for i in range(21)]),(3,'recovery',[1.5+i*.1 for i in range(37)])]:
    shots.extend((style,age,0,f'{label}-{i:03d}') for i,age in enumerate(ages))
shots.extend((style,.16,0,label) for style,label in [(1,'divine-peak'),(2,'aurora-peak')])
shots.extend((style,age,view,f'{label}-view{view}') for style,age,label in [(0,.16,'healing'),(3,3.,'recovery')] for view in (1,2))
state={'i':0,'shot':False,'at':time.monotonic(),'initial':True}

def start_loop():
    loop={'age':0.}
    def advance(delta):
        loop['age']+=min(delta,.05)
        t=loop['age']%11
        style=0 if t<2 else 3
        age=t if t<2 else t-2
        cam=cameras[0]
        for i,fx in enumerate(effects):
            fx.set_is_temporarily_hidden_in_editor(i!=style)
            if i==style:fx.preview_at(age,cam)
        title.text_render.set_text('HEILUNG - ENTWURF' if style==0 else 'WIEDERHERSTELLUNG - ENTWURF')
        title.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(title.get_actor_location(),cam),False)
        editor.set_level_viewport_camera_info(cam,unreal.MathLibrary.find_look_at_rotation(cam,center))
    unreal._celest_healing_loop=unreal.register_slate_post_tick_callback(advance)

def select():
    style,age,view,label=shots[state['i']]
    cam=cameras[view]
    for i,fx in enumerate(effects):
        fx.set_is_temporarily_hidden_in_editor(i!=style)
        if i==style:fx.preview_at(age,cam)
    title.text_render.set_text(['HEILUNG - ENTWURF','GOETTLICHE HEILUNG - ENTWURF','KUSS DER AURORA - ENTWURF','WIEDERHERSTELLUNG - ENTWURF'][style])
    title.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(title.get_actor_location(),cam),False)
    editor.set_level_viewport_camera_info(cam,unreal.MathLibrary.find_look_at_rotation(cam,center))

def tick(delta):
    elapsed=time.monotonic()-state['at']
    if not state['shot'] and elapsed>(8 if state['initial'] else .18):
        path=out/(shots[state['i']][3]+'.png')
        unreal.AutomationLibrary.take_high_res_screenshot(960,800,str(path))
        state.update(shot=True,at=time.monotonic(),initial=False)
    elif state['shot'] and elapsed>.18:
        if state['i']+1<len(shots):
            state.update(i=state['i']+1,shot=False,at=time.monotonic());select()
        else:
            unreal.unregister_slate_post_tick_callback(unreal._celest_healing_review)
            state.update(i=4);select();levels.save_current_level()
            (out/'review.json').write_text(json.dumps({'map':world.get_path_name(),'shots':shots,'recipientAnimationModified':False,'runtimeConnected':False,'recoveryTicks':[3,6,9,12,15]},indent=2))
            unreal.SystemLibrary.quit_editor()

if '-CelestHealingLoop' in unreal.SystemLibrary.get_command_line():start_loop()
else:
    select();unreal._celest_healing_review=unreal.register_slate_post_tick_callback(tick)
unreal.log('[CelestHealing] Two recipient effect drafts queued for visual review')
