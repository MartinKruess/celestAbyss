"""Adjust only the isolated review lighting after judging the first captures."""
import unreal as u

levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Creatures/Slimes/Prototype/L_SlimeReview')
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    label=actor.get_actor_label()
    intensity={'Slime Review Key':.7,'Slime Review Softbox':60.,
               'Slime Review Rim':100.,'Slime Review Ambient':.4}.get(label)
    if intensity is not None:
        actor.light_component.set_editor_property('intensity',intensity)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
eye=u.Vector(130,-185,105)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,0,37)))
assert levels.save_current_level()
u.log('SLIME_REVIEW_LIGHTING_SAVED')
