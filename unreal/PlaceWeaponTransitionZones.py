"""Place reusable gate boxes in the saved user testmap, without editing geometry."""
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

ROOT = Path(globals().get('__file__', 'D:/Projects/celestAbyss/unreal/PlaceWeaponTransitionZones.py')).resolve().parents[1]
assert Path(u.Paths.project_dir()).resolve() == Path('E:/CelestAbyss_UE/CelestAbyss')
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_name() == 'Lvl_ThirdPerson'
backup = ROOT / 'tmp/before-weapon-zone-placement' / datetime.now().strftime('%Y%m%d-%H%M%S')
backup.mkdir(parents=True)
content = Path(u.Paths.project_content_dir())
shutil.copy2(content / 'ThirdPerson/Lvl_ThirdPerson.umap', backup / 'Lvl_ThirdPerson.umap')
for kind in ('__ExternalActors__', '__ExternalObjects__'):
    source = content / kind / 'ThirdPerson/Lvl_ThirdPerson'
    if source.exists():
        shutil.copytree(source, backup / kind / 'ThirdPerson/Lvl_ThirdPerson')

assets = u.EditorAssetLibrary
path = '/Game/Combat/World/BP_WeaponTransitionZone'
blueprint = u.load_asset(path) if assets.does_asset_exist(path) else None
if not blueprint:
    factory = u.BlueprintFactory()
    factory.set_editor_property('parent_class', u.CelestWeaponTransitionZone)
    blueprint = u.AssetToolsHelpers.get_asset_tools().create_asset('BP_WeaponTransitionZone', '/Game/Combat/World', u.Blueprint, factory)
assert blueprint and assets.save_loaded_asset(blueprint, False)
actor_class = assets.load_blueprint_class(path)
subsystem = u.get_editor_subsystem(u.EditorActorSubsystem)
existing = {a.get_actor_label(): a for a in subsystem.get_all_level_actors()}
rows = []
zones = [dict(label='Waffenuebergang | Stadttor ' + name, position=[1950,y,100], yaw=0, extent=[100,250,180])
         for name,y in (('Nord',-550),('Sued',550))]
training = json.loads((ROOT / 'data/dev-map-layout.json').read_text(encoding='utf-8'))['trainingArea']['entrance']
zones.append(dict(label='Waffenuebergang | Trainingsplatz', **training))
for zone in zones:
    label = zone['label']
    position = u.Vector(*zone['position'])
    rotation = u.Rotator(yaw=zone['yaw'])
    actor = existing.get(label)
    if not actor:
        actor = subsystem.spawn_actor_from_class(actor_class, position, rotation)
        actor.set_actor_label(label)
    actor.set_actor_location(position, False, False)
    actor.set_actor_rotation(rotation, False)
    actor.set_actor_scale3d(u.Vector(1, 1, 1))
    actor.transition_area.set_box_extent(u.Vector(*zone['extent']))
    rows.append(zone)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
(ROOT / 'unreal/AnimationWork/weapon-transition-zones.json').write_text(json.dumps(dict(
    map='/Game/ThirdPerson/Lvl_ThirdPerson', blueprint=path, combatAxis='+X', gates=rows),indent=2)+'\n',encoding='utf-8')
u.log('WEAPON_TRANSITION_ZONES_SAVED')
