"""Reuse the preview's procedural ornaments, with no baked text or example level."""
from pathlib import Path
root=Path(__file__).resolve().parent.parent
source=(root/'unreal/BuildLevelUpDraftGraphics.py').read_text(encoding='utf-8')
source=source.replace("tmp/level-up-draft", "tmp/level-up-runtime")
source='\n'.join(line for line in source.splitlines() if not line.startswith('d.text('))
source=source.replace('Heading25Halo.png','OrnamentsHalo.png').replace('Heading25.png','Ornaments.png')
exec(compile(source,str(root/'unreal/BuildLevelUpDraftGraphics.py'),'exec'),{'__file__':str(root/'unreal/BuildLevelUpDraftGraphics.py')})
