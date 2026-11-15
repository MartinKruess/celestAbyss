import unreal as u

u.EditorPythonScripting.set_keep_python_script_alive(True)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert 'L_DeadlyDanceReview' in editor.get_editor_world().get_name()
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
assert len([actor for actor in actors if isinstance(actor, u.SkeletalMeshActor)]) == 9
assert len([actor for actor in actors if isinstance(actor, u.LevelSequenceActor)]) == 1
eye = u.Vector(70, 1220, 1450)
look = u.MathLibrary.find_look_at_rotation(eye, u.Vector(-30, 20, 70))
editor.set_level_viewport_camera_info(eye, look)

ticks = 0
def align_camera(delta):
    global ticks
    ticks += 1
    if ticks >= 8:
        editor.set_level_viewport_camera_info(eye, look)
        u.unregister_slate_post_tick_callback(u._deadly_dance_align)

u._deadly_dance_align = u.register_slate_post_tick_callback(align_camera)
u.EditorLevelLibrary.editor_play_simulate()
u.log('DEADLY_DANCE_REOPENED 8 targets and 1 autoplay loop')
