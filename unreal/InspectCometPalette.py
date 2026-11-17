"""Read loaded palette parameters and actual projectile assignments; no mutations."""
import unreal,json,time
from pathlib import Path
edit=unreal.MaterialEditingLibrary
report={'palettes':{},'projectiles':[],'errors':[]}
for name in ['Herbalist','Ritualist','Luminet','Healer']:
    report['palettes'][name]={}
    for part in ['Core','Glow','Tail']:
        path='/Game/Combat/Materials/AutoAttacks/MI_AutoAttack_'+name+'_'+part
        material=unreal.load_asset(path)
        values={'path':path,'loaded':material is not None}
        if material:
            for key in ['EnergyColor','HotColor']:
                color=edit.get_material_instance_vector_parameter_value(material,key)
                values[key]=[color.r,color.g,color.b,color.a]
        report['palettes'][name][part]=values
output=Path('D:/Projects/celestAbyss/tmp/comet-palette-inspection.json')
output.write_text(json.dumps(report,indent=2))
started=time.monotonic();control={'handle':None,'seen':set()}
cls=unreal.load_class(None,'/Script/CelestFrontendApi.CelestMagicProjectile')
def tick(delta):
    try:
        world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        if world:
            for actor in unreal.GameplayStatics.get_all_actors_of_class(world,cls):
                if actor.get_name() in control['seen']:continue
                control['seen'].add(actor.get_name())
                report['projectiles'].append({'name':actor.get_name(),'class':actor.get_class().get_name(),'parts':[{'name':c.get_name(),'material':c.get_material(0).get_path_name() if c.get_material(0) else None} for c in actor.get_components_by_class(unreal.StaticMeshComponent)]})
                output.write_text(json.dumps(report,indent=2))
        if time.monotonic()-started>25:
            unreal.unregister_slate_post_tick_callback(control['handle'])
            unreal.log('[CelestPaletteInspect] Done; observer removed.')
    except Exception as error:
        unreal.unregister_slate_post_tick_callback(control['handle']);report['errors'].append(str(error));output.write_text(json.dumps(report,indent=2))
control['handle']=unreal.register_slate_post_tick_callback(tick)
unreal.log('[CelestPaletteInspect] Loaded parameters recorded; observing projectiles for 25 seconds.')
