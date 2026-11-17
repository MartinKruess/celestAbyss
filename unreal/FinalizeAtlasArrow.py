"""Generate distance LODs in a full editor outside PIE, after BuildAtlasArrow."""
import json
from pathlib import Path
import unreal
sub=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
if sub is None:raise RuntimeError('Use a full editor, not a commandlet')
results=[]
for name in ['SM_Arrow_Atlas','SM_Bolt_Atlas']:
    mesh=unreal.load_asset('/Game/Combat/Projectiles/Arrow/Atlas/'+name)
    options=unreal.StaticMeshReductionOptions();options.auto_compute_lod_screen_size=False
    options.reduction_settings=[unreal.StaticMeshReductionSettings(percent_triangles=r,screen_size=s) for r,s in [(1.,1.),(.35,.18),(.12,.055)]]
    if sub.set_lods(mesh,options)!=3:raise RuntimeError('Could not generate all LODs for '+name)
    unreal.EditorAssetLibrary.set_metadata_tag(mesh,'Celest.AtlasLODCount','3')
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):raise RuntimeError('Could not save '+name)
    results.append({'name':name,'lods':3,'targetRatios':[1,.35,.12]})
(Path(unreal.Paths.project_saved_dir())/'arrow-atlas-lods.json').write_text(json.dumps(results,indent=2)+'\n',encoding='utf-8')
unreal.log('[CelestArrowAtlas] Both models finalized with three LODs')
