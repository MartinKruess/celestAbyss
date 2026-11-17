import unreal as u

u.EditorPythonScripting.set_keep_python_script_alive(True)

level = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert 'L_RogueSkillLoops' in level.get_name(), level.get_name()
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
figures = [actor for actor in actors if isinstance(actor, u.SkeletalMeshActor)]
players = [actor for actor in actors if isinstance(actor, u.LevelSequenceActor)]
assert len(figures) == 12, len(figures)
assert len(players) == 9, len(players)
for player in players:
    settings = player.get_editor_property('playback_settings')
    assert settings.get_editor_property('auto_play')
    assert settings.get_editor_property('loop_count').get_editor_property('value') == -1
    sequence = player.get_sequence()
    assert len(sequence.get_bindings()) == 1
    track = sequence.get_bindings()[0].get_tracks()[0]
    assert len(track.get_sections()) == 1
u.log('ROGUE_REVIEW_REOPENED 12 figures and 9 autoplay loops')
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
eye = u.Vector(0, 750, 1440)
look = u.MathLibrary.find_look_at_rotation(eye, u.Vector(0, -205, 100))
editor.set_level_viewport_camera_info(eye, look)
ticks = 0
def align(delta):
    global ticks
    ticks += 1
    if ticks < 8:
        return
    editor.set_level_viewport_camera_info(eye, look)
    u.unregister_slate_post_tick_callback(u._rogue_align)
u._rogue_align = u.register_slate_post_tick_callback(align)
u.EditorLevelLibrary.editor_play_simulate()
