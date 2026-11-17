import json
from pathlib import Path
import unreal
path='/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_stormforwads'
refs=unreal.EditorAssetLibrary.find_package_referencers_for_asset(path,True)
Path('D:/Projects/celestAbyss/tmp/shield-storm/dash-copy-references.json').write_text(json.dumps({'asset':path,'referencers':[str(r) for r in refs]},indent=2))
