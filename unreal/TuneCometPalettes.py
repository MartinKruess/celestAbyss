"""Reduce washed-out highlights on three class palettes; preserve Herbalist/graphs."""
import unreal,json
from pathlib import Path
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE after returning to character selection first.')
edit=unreal.MaterialEditingLibrary
before=json.loads(Path('D:/Projects/celestAbyss/tmp/comet-palette-inspection.json').read_text())
palettes={
    'Ritualist':((.004,.006,.012),(.055,.065,.085)),
    'Luminet':((.12,.07,.55),(.20,.11,.50)),
    'Healer':((.015,.22,.65),(.08,.26,.48)),
}
pending=[]
def values(color):return [color.r,color.g,color.b,color.a]
def same(a,b):return all(abs(x-y)<.00001 for x,y in zip(a,b))
for name,(body,hot) in palettes.items():
    for part in ['Core','Glow','Tail']:
        path='/Game/Combat/Materials/AutoAttacks/MI_AutoAttack_'+name+'_'+part
        material=unreal.load_asset(path)
        if not material:raise RuntimeError('Missing '+path)
        for key in ['EnergyColor','HotColor']:
            actual=values(edit.get_material_instance_vector_parameter_value(material,key))
            expected=before['palettes'][name][part][key]
            desired=list(body if key=='EnergyColor' else hot)+[1]
            if not same(actual,expected) and not same(actual,desired):raise RuntimeError('Separate user edits on '+path+' '+key)
        pending.append((material,body,hot))
report=[]
for material,body,hot in pending:
    for key,color in [('EnergyColor',body),('HotColor',hot)]:
        edit.set_material_instance_vector_parameter_value(material,key,unreal.LinearColor(*color,1))
    edit.update_material_instance(material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):raise RuntimeError('Cannot save '+material.get_path_name())
    saved={'material':material.get_path_name()}
    for key,expected in [('EnergyColor',body),('HotColor',hot)]:
        actual=values(edit.get_material_instance_vector_parameter_value(material,key))
        if not same(actual,list(expected)+[1]):raise RuntimeError('Parameter readback mismatch')
        saved[key]=actual
    report.append(saved)
Path('D:/Projects/celestAbyss/tmp/comet-palette-tuned.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestPaletteTune] Nine instances saved and verified; Herbalist and all shared material graphs preserved.')
