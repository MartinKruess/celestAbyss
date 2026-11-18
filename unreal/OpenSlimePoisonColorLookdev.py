"""Focus the five poison feeding checkpoints for colour review."""
from pathlib import Path
import runpy
import unreal as u
runpy.run_path(str(Path(__file__).with_name('OpenSlimeLookdev.py')))
eye=u.Vector(0,-320,260)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,-80,32)))
u.log('POISON_COLOUR_REVIEW_OPEN: five checkpoints; updated preview only.')
