import unreal,json
from pathlib import Path
root=Path('D:/Projects/celestAbyss');p=root/'tmp/knight-four-states.json';rows=json.loads(p.read_text())
for row in rows:
 if row['state']=='Idle':continue
 name='A_Knight_'+row['state']+'_GripReview';clip=unreal.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,'/Game/Combat/Animations/Knight/Drafts',unreal.load_asset(row['asset']));assert clip
 unreal.EditorAssetLibrary.save_loaded_asset(clip,False);row['asset']=clip.get_path_name()
p.write_text(json.dumps(rows,indent=2));unreal.SystemLibrary.quit_editor()
