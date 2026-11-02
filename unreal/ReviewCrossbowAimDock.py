"""Read-only pose/contact review of state 02, then state 04; never edits state 04."""
import unreal,time,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
for key in ['_crossbow_states_tick','_crossbow_grip_review_tick']:
    if hasattr(unreal,key):unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
all_actors=actors.get_all_level_actors()
items=[]
for label,path in [('04 Fire - reduced recoil','A_Crossbow_Fire_Soft')]:
    actor=next(a for a in all_actors if a.get_actor_label()=='Crossbow - '+label)
    weapon=next(a for a in all_actors if a.get_actor_label()=='Dummy crossbow - '+label)
    clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/'+path)
    items.append((actor,weapon,clip))
out=Path('D:/Projects/celestAbyss/tmp/crossbow-aim-dock-review');out.mkdir(exist_ok=True)
shots=[(i,p,v) for i in [0] for p in [0.,.5] for v in range(3)]
state={'i':0,'at':time.monotonic(),'shot':False};report=[]
def select():
    i,p,v=shots[state['i']];actor,weapon,clip=items[i];mesh=actor.skeletal_mesh_component
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,p*clip.get_play_length())
    center=(mesh.get_socket_location('hand_r')+mesh.get_socket_location('hand_l'))*.5
    offsets=[unreal.Vector(-95,75,35),unreal.Vector(100,55,25),unreal.Vector(-1,0,140)]
    eye=center+offsets[v];editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
    if v==0:
        wt=weapon.get_actor_transform();points={}
        for name in ['hand_r','hand_l','middle_01_r','middle_02_r','middle_01_l','middle_02_l']:
            t=wt.inverse_transform_location(mesh.get_socket_location(name));points[name]=[t.x,t.y,t.z]
        report.append(dict(state=4,phase=p,bonesInWeaponSpace=points))
def tick(dt):
    elapsed=time.monotonic()-state['at']
    if not state['shot'] and elapsed>.65:
        i,p,v=shots[state['i']];unreal.AutomationLibrary.take_high_res_screenshot(900,700,str(out/f'{i}-{int(p*10)}-{v}.png'))
        state.update(shot=True,at=time.monotonic())
    elif state['shot'] and elapsed>.55:
        state['i']+=1
        if state['i']>=len(shots):
            unreal.unregister_slate_post_tick_callback(unreal._crossbow_grip_review_tick);delattr(unreal,'_crossbow_grip_review_tick')
            Path('D:/Projects/celestAbyss/tmp/crossbow-aim-dock-review.json').write_text(json.dumps(report,indent=2))
            actor,weapon,clip=items[0]
            unreal.CelestBreathingEditorLibrary.preview_animation_pose(actor.skeletal_mesh_component,clip,0)
            center=(actor.skeletal_mesh_component.get_socket_location('hand_r')+actor.skeletal_mesh_component.get_socket_location('hand_l'))*.5
            eye=center+unreal.Vector(-75,55,20)
            editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
            unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
            unreal.log('CROSSBOW_GRIP_REVIEW_COMPLETE')
        else:state.update(shot=False,at=time.monotonic());select()
for cmd in ['r.EyeAdaptationQuality 0','r.AntiAliasingMethod 0','r.MotionBlurQuality 0','ShowFlag.Grid 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)
select();unreal._crossbow_grip_review_tick=unreal.register_slate_post_tick_callback(tick)
