import json
from pathlib import Path
import unreal
unreal.EditorLoadingAndSavingUtils.load_map('/Game/ThirdPerson/Lvl_ThirdPerson')
rows=[]
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if not isinstance(actor,unreal.StaticMeshActor): continue
    comp=actor.static_mesh_component
    origin,extent=actor.get_actor_bounds(False)
    rows.append(dict(label=actor.get_actor_label(),location=list(actor.get_actor_location().to_tuple()),center=list(origin.to_tuple()),extent=list(extent.to_tuple()),materials=[m.get_name() if m else '' for m in comp.get_materials()]))
(Path(__file__).parent.parent/'tmp/movement-test-map.json').write_text(json.dumps(rows,indent=2))
