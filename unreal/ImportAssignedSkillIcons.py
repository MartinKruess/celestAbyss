"""Import approved skill textures and verify IDs and source hashes in Unreal."""
import hashlib
import json
from pathlib import Path
import unreal

root=Path(__file__).resolve().parents[1]
manifest=json.loads((root/'unreal/UI/Icons/Skills/assigned-icons.json').read_text(encoding='utf-8'))
entries=manifest['icons']+manifest.get('references',[])
tools=unreal.AssetToolsHelpers.get_asset_tools()
results=[]
for entry in entries:
    source=root/entry['source']
    if hashlib.sha256(source.read_bytes()).hexdigest()!=entry['sha256']:
        raise RuntimeError(f'Source changed: {source}')
    texture=unreal.load_asset(entry['assetPath']) if unreal.EditorAssetLibrary.does_asset_exist(entry['assetPath']) else None
    unchanged=isinstance(texture,unreal.Texture2D) and unreal.EditorAssetLibrary.get_metadata_tag(texture,'Celest.SourceSHA256')==entry['sha256'] and unreal.EditorAssetLibrary.get_metadata_tag(texture,'Celest.SkillNumber')==str(entry['number'])
    if not unchanged:
        task=unreal.AssetImportTask()
        task.filename=str(source)
        task.destination_path='/Game/UI/Icons/Skills/Assigned'
        task.destination_name=entry['assetName']
        task.automated=True
        task.replace_existing=True
        task.save=True
        tools.import_asset_tasks([task])
        texture=unreal.load_asset(entry['assetPath'])
    if not isinstance(texture,unreal.Texture2D):
        raise RuntimeError(f'Missing skill texture: {entry["assetPath"]}')
    if not unchanged:
        texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
        texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property('max_texture_size',512)
        texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        unreal.EditorAssetLibrary.set_metadata_tag(texture,'Celest.SkillNumber',str(entry['number']))
        unreal.EditorAssetLibrary.set_metadata_tag(texture,'Celest.SourceSHA256',entry['sha256'])
        if not unreal.EditorAssetLibrary.save_loaded_asset(texture):
            raise RuntimeError(f'Could not save {entry["assetPath"]}')
    if unreal.EditorAssetLibrary.get_metadata_tag(texture,'Celest.SkillNumber')!=str(entry['number']):
        raise RuntimeError('Skill metadata mismatch')
    results.append(dict(number=entry['number'],assetPath=texture.get_path_name(),sha256=entry['sha256']))
report=Path(unreal.Paths.project_saved_dir())/'skill-icons-import.json'
report.write_text(json.dumps(dict(count=len(results),icons=results),indent=2)+'\n',encoding='utf-8')
unreal.log(f'[CelestSkillIcons] Imported and verified {len(results)} retained images including selections and references; report: {report}')
