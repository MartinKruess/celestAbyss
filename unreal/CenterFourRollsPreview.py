unreal.unregister_slate_post_tick_callback(unreal._four_rolls_tick)
def tick(dt):
 t=(time.monotonic()-start)%3.3
 for i,(mesh,clip) in enumerate(rows):
  at=min(t,clip.get_play_length()-.001)
  pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,at,unreal.AnimPoseEvaluationOptions())
  p=unreal.AnimPoseExtensions.get_bone_pose(pose,'pelvis',unreal.AnimPoseSpaces.WORLD).translation
  mesh.get_owner().set_actor_location(unreal.Vector(-p.x,(i-1.5)*430-p.y,0),False,False)
  unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,at)
unreal._four_rolls_tick=unreal.register_slate_post_tick_callback(tick)
unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),'DisableAllScreenMessages')
unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),'ShowFlag.Billboard 0')
