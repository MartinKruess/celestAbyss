"""Import approved pet portraits unchanged, with explicit UI texture settings."""
from pathlib import Path
import json,hashlib
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
folder='/Game/UI/Icons/Inventory'
report=[]
for source,name in [('blueslime','BlueSlime'),('giantblueslime','GiantBlueSlime'),('greenslime','PoisonSlime'),('ironslime','IronSlime')]:
    file=ROOT/'unreal/UI/Portraits/Slimes'/f'{source}.png'
    task=u.AssetImportTask();task.set_editor_property('filename',str(file))
    task.set_editor_property('destination_path',folder);task.set_editor_property('destination_name','T_Companion'+name)
    task.set_editor_property('automated',True);task.set_editor_property('replace_existing',True)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture=u.load_asset(folder+'/T_Companion'+name);assert isinstance(texture,u.Texture2D)
    for key,value in [('lod_group',u.TextureGroup.TEXTUREGROUP_UI),('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON),
                      ('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS),('srgb',True),('max_texture_size',512)]:
        texture.set_editor_property(key,value);assert texture.get_editor_property(key)==value
    assert u.EditorAssetLibrary.save_loaded_asset(texture,False)
    report.append({'source':str(file.relative_to(ROOT)),'sourceSha256':hashlib.sha256(file.read_bytes()).hexdigest(),'asset':texture.get_path_name(),'uiMaximumSize':512})
out=ROOT/'output/slime-portraits';out.mkdir(parents=True,exist_ok=True)
(out/'import.json').write_text(json.dumps(report,indent=2));u.log('SLIME_PORTRAITS_IMPORTED');u.SystemLibrary.quit_editor()
