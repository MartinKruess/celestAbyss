"""Open saved candidates individually and keep the review editor alive."""
import json,time
from pathlib import Path
import unreal
root=Path(__file__).resolve().parent.parent
assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
rows=json.loads((root/'unreal/ArtSource/Animations/Adventurer20261106/manifest.json').read_text())
assets=[unreal.load_asset(r['asset']) for r in rows]
assert len(assets)==8 and all(assets)
subsystem=unreal.get_editor_subsystem(unreal.AssetEditorSubsystem)
state={'index':0,'at':time.monotonic()}
def tick(dt):
    if time.monotonic()-state['at']<1.0:return
    asset=assets[state['index']]
    assert subsystem.open_editor_for_assets([asset])
    unreal.log('[AdventurerReview] Opened '+asset.get_name())
    state.update(index=state['index']+1,at=time.monotonic())
    if state['index']==len(assets):
        unreal.unregister_slate_post_tick_callback(unreal._adventurer_open_tabs)
        unreal.log('[AdventurerReview] All eight tabs ready; editor remains open.')
unreal._adventurer_open_tabs=unreal.register_slate_post_tick_callback(tick)
