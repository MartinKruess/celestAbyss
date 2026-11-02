"""Save the user's accepted clips and export the review docks without rebaking poses."""
import unreal,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows=[]
for n,label,asset in [(1,'City - on back','Idle_Stowed'),(2,'Outside - drawn idle','Idle_Drawn'),(3,'Run - Rifle','Rifle_Run'),(4,'Fire - reduced recoil','Fire_Soft')]:
 w=next(a for a in actors if a.get_actor_label()==f'Dummy crossbow - {n:02d} '+label)
 root=w.get_editor_property('root_component');p=root.get_editor_property('relative_location');r=root.get_editor_property('relative_rotation')
 path='/Game/Combat/Animations/Crossbow/Working/A_Crossbow_'+asset
 clip=unreal.load_asset(path);unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
 rows.append(dict(state=n,asset=path,socket=str(root.get_attach_socket_name()),location=[p.x,p.y,p.z],rotation=[r.pitch,r.yaw,r.roll]))
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
dest=Path('D:/Projects/celestAbyss/unreal/ArtSource/Animations/Weapons20261102/accepted-crossbow.json');dest.write_text(json.dumps(dict(status='User accepted 2026-11-02',rows=rows),indent=2))
header=['#pragma once','// Docks exported from the user-accepted review scene; cosmetic only.','namespace CelestCrossbowPose {','inline FTransform Dock(uint8 State) {','switch(State) {']
for row in rows:
 p=row['location'];r=row['rotation'];header.append('case %d: return FTransform(FRotator(%.12g,%.12g,%.12g),FVector(%.12g,%.12g,%.12g));'%(row['state'],*r,*p))
header+=['default: return FTransform::Identity;','}','}','}']
Path('D:/Projects/celestAbyss/unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestCrossbowPose.h').write_text('\n'.join(header)+'\n')
unreal.log('CROSSBOW_ACCEPTED_EXPORTED')
