"""Move the review crossbows 5 cm forward along the weapon, keeping poses intact."""
from pathlib import Path
import json
import unreal
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rows=[]
for bow in actors.get_all_level_actors():
    if not isinstance(bow,unreal.CelestPrototypeCrossbow) or not bow.get_actor_label().startswith('Dummy crossbow - '):continue
    if 'CrossbowDockForward5cm' in [str(t) for t in bow.tags]:
        rows.append({'actor':bow.get_actor_label(),'forwardCentimeters':5,'alreadyApplied':True});continue
    before=bow.get_actor_location();delta=bow.get_actor_forward_vector()*5
    bow.set_actor_location(before+delta,False,False)
    bow.tags=list(bow.tags)+['CrossbowDockForward5cm']
    actual=bow.get_actor_location()-before
    assert abs(actual.length()-5)<.01
    rows.append({'actor':bow.get_actor_label(),'forwardCentimeters':actual.length()})
assert rows,'No unadjusted crossbow review actors found'
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
Path('D:/Projects/celestAbyss/tmp/crossbow-shoulder-fit.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
unreal.log('CROSSBOW_SHOULDER_FIT: moved '+str(len(rows))+' weapons 5 cm forward; original animations unchanged.')
