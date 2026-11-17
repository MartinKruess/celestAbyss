import unreal, runpy
r=runpy.run_path('D:/Projects/celestAbyss/unreal/GestureRig.py')
ed=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
a=next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if a.get_actor_label()=='Bow state - Prepare')
focus=a.get_actor_location()+unreal.Vector(0,0,100)
delta=r['add'](r['mul'](r['forward'],260),r['add'](r['mul'](r['right'],70),(0,0,20)))
eye=focus+unreal.Vector(*delta)
ed.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,focus))
