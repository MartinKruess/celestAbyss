"""Read-only training readout snapshot. Trigger T/G using real game input first.

Editor Python forces RPC callspace to local (Actor.cpp/GetFunctionCallspace),
so do not invoke attack RPCs or their callers from this script.
"""
import unreal
import json
import re
from pathlib import Path

world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
targets=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.load_class(None,'/Script/CelestFrontendApi.CelestTrainingTarget'))
rows=[]
for target in targets:
    text=str(target.get_component_by_class(unreal.TextRenderComponent).get_editor_property('Text'))
    rows.append({'target':int(re.search(r'TRAININGSZIEL (\d+)',text).group(1)),
                 'hits':int(re.search(r'Treffer: (\d+)',text).group(1)),
                 'total_damage':float(re.search(r'Gesamtschaden: ([\d.]+)',text).group(1)),
                 'readout':text,'location':list(target.get_actor_location().to_tuple())})
Path('D:/Projects/celestAbyss/tmp/training-runtime-check.json').write_text(json.dumps({'targets':sorted(rows,key=lambda x:x['target'])},indent=2))
unreal.log('[CelestTrainingCheck] Read-only snapshot saved; no callback or gameplay changes.')
