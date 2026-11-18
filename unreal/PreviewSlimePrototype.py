"""Open the isolated slime review; -SlimeCapture produces phase captures then exits."""
import json
import time
from pathlib import Path
import unreal as u

if '-SlimeCapture' in u.SystemLibrary.get_command_line():
    u.EditorPythonScripting.set_keep_python_script_alive(True)
ROOT=Path(__file__).resolve().parents[1]
DEST='/Game/Creatures/Slimes/Prototype'
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'Finish gameplay before opening the review'
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level(DEST+'/L_SlimeReview')
levels.editor_set_game_view(True)
world=editor.get_editor_world()
for command in ['r.EyeAdaptationQuality 0','r.BloomQuality 2','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    u.SystemLibrary.execute_console_command(world,command)
u.get_editor_subsystem(u.EditorActorSubsystem).clear_actor_selection_set()
sequence=u.load_asset(DEST+'/LS_SlimeReview')
if '-SlimeAttackOnly' in u.SystemLibrary.get_command_line():
    sequence=u.load_asset(DEST+'/LS_SlimeAttackReview')
    assert sequence
    for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        if isinstance(actor,u.LevelSequenceActor):
            actor.set_sequence(sequence)
sequencer=u.LevelSequenceEditorBlueprintLibrary
assert sequencer.open_level_sequence(sequence)
sequencer.set_current_time(0)
attack_only='-SlimeAttackOnly' in u.SystemLibrary.get_command_line()
eye=u.Vector(120,-370,170) if attack_only else u.Vector(130,-185,105)
center=u.Vector(55,0,65) if attack_only else u.Vector(0,0,37)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,center))
if '-SlimeCapture' not in u.SystemLibrary.get_command_line():
    sequencer.close_level_sequence()
    levels.editor_play_simulate()
    u.log('SLIME_REVIEW_OPEN: idle, hop, body strike, collapse, puddle; 8 second visual loop.')
else:
    output=ROOT/'output/slime-prototype'; output.mkdir(parents=True,exist_ok=True)
    views=[('01-blue-wild',0,(130,-185,105)),('02-front',0,(0,-230,90)),
           ('03-hop',145,(130,-220,140)),('04-body-strike',264,(130,-220,120)),
           ('05-puddle',425,(130,-220,120)),('06-top',0,(0,-30,270))]
    state={'index':0,'at':time.monotonic(),'shot':False,'files':[]}

    def focus():
        name,frame,xyz=views[state['index']]
        sequencer.set_current_time(frame)
        eye=u.Vector(*xyz)
        editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,0,37)))

    def tick(delta):
        now=time.monotonic()
        if not state['shot'] and now-state['at']>5:
            target=output/(views[state['index']][0]+'.png')
            state.update(shot=True,at=now)
            state['files'].append(str(target))
            u.AutomationLibrary.take_high_res_screenshot(1440,1000,str(target))
        elif state['shot'] and now-state['at']>3:
            if state['index']==len(views)-1:
                (output/'captures.json').write_text(json.dumps(state['files'],indent=2),encoding='utf-8')
                u.unregister_slate_post_tick_callback(u._slime_capture_tick)
                u.SystemLibrary.quit_editor()
                return
            state.update(index=state['index']+1,shot=False,at=now)
            focus()

    focus()
    u._slime_capture_tick=u.register_slate_post_tick_callback(tick)
