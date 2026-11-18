"""Open the saved expression study, focused on the Blue comparison row."""
import runpy
from pathlib import Path
import unreal as u
runpy.run_path(str(Path(__file__).with_name('OpenSlimeLookdev.py')))
eye=u.Vector(0,-690,145)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,-340,35)))
u.log('SLIME_FACE_REVIEW_OPEN: four fixed expressions; wild and pet-age examples below.')
