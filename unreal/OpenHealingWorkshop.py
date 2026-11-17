"""Open the agreed recipient effect family in the isolated editor only."""
from pathlib import Path
root=Path('D:/Projects/celestAbyss')
for script in ['ReviewHealingEffects.py','PreviewHealingMist.py']:
    path=root/'unreal'/script
    exec(compile(path.read_text(),str(path),'exec'))
