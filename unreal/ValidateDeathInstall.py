"""Check installed native death UI and existing animation before normal login."""
import json,runpy
from pathlib import Path
import unreal
assert unreal.CelestDeathScreen
animation=unreal.load_asset('/Game/Combat/Animations/Wizard/A_Herby_DieAnim')
mesh=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
assert animation and mesh and animation.get_skeleton()==mesh.get_editor_property('skeleton')
Path('D:/Projects/celestAbyss/tmp/death-installed-validation.json').write_text(json.dumps({
 'deathScreenClass':True,'animation':animation.get_path_name(),'skeletonCompatible':True,
 'deathAnimationSeconds':1.4,'screenDelayAfterAnimation':.5,'personalPlayTest':'pending'},indent=2))
unreal.log('[CelestDeath] Installed native death screen and compatible death animation validated.')
runpy.run_path(str(Path(__file__).with_name('DevelopmentEntry.py')),run_name='__death_entry__')
