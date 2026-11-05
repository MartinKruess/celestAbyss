"""Read the saved four-figure reference; do not rebuild or change its docks."""
import json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Combat/Previews/L_KnightStatesGripReview')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows=[]
for state in ['Idle','Prepare','Ready','Fight']:
    actor=next(a for a in actors if a.get_actor_label().endswith('Knight - '+state))
    parts={}
    for name in ['SM_KnightSword','SM_KnightShield']:
        weapon=next(a for a in actors if a.get_actor_label()==state+' - '+name)
        c=weapon.get_editor_property('root_component')
        rotation=c.get_editor_property('relative_rotation')
        parts[name]=dict(socket=str(c.get_attach_socket_name()),position=list(c.get_editor_property('relative_location').to_tuple()),rotation=[rotation.pitch,rotation.yaw,rotation.roll],quaternion=list(rotation.quaternion().to_tuple()),scale=list(c.get_editor_property('relative_scale3d').to_tuple()))
    rows.append(dict(state=state,docks=parts))
(root/'unreal/AnimationWork/Knight/runtime-reference-docks.json').write_text(json.dumps(rows,indent=2))
# Native FRotator and Python's to_tuple have different component ordering.
# Transfer the exact stored quaternion instead of interpreting Euler tuples.
lines=['#pragma once','#include "CoreMinimal.h"','// Exported from the saved L_KnightStatesGripReview; keep user-authored docks.','namespace CelestKnightPose {','inline FName Socket(uint8 State,bool Shield) {','static const TCHAR* Names[4][2]={']
for row in rows:
    lines.append('{'+','.join('TEXT("'+row['docks'][name]['socket']+'")' for name in ['SM_KnightSword','SM_KnightShield'])+'},')
lines+=['};return Names[FMath::Min<int32>(State,3)][Shield?1:0];}','inline FTransform Dock(uint8 State,bool Shield) {','static const FTransform Values[4][2]={']
for row in rows:
    parts=[]
    for name in ['SM_KnightSword','SM_KnightShield']:
        d=row['docks'][name]
        def values(key):return ','.join(format(v,'.12g') for v in d[key])
        parts.append('FTransform(FQuat('+values('quaternion')+'),FVector('+values('position')+'),FVector('+values('scale')+'))')
    lines.append('{'+','.join(parts)+'},')
lines+=['};return Values[FMath::Min<int32>(State,3)][Shield?1:0];}','}']
(root/'unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Public/CelestKnightPose.h').write_text('\n'.join(lines)+'\n')
unreal.SystemLibrary.quit_editor()
