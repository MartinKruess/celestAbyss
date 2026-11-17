"""Read-only comparison of downloaded FBX files with existing animation imports."""
import hashlib,json,re
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
folder=Path('C:/Users/Nitram-PC/Downloads/animations')
downloads=[]
for file in sorted(folder.glob('*.fbx')):
    data=file.read_bytes()
    downloads.append(dict(file=str(file),name=file.stem,bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),
        mixamo=b'mixamorig' in data,fbxVersion=int.from_bytes(data[23:27],'little') if data.startswith(b'Kaydara FBX Binary') else None,
        matches=[]))
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
assets=registry.get_assets_by_class(unreal.TopLevelAssetPath('/Script/Engine','AnimSequence'),True)
for entry in assets:
    asset=entry.get_asset()
    source=asset.get_editor_property('asset_import_data')
    filenames=source.extract_filenames() if source else []
    for item in downloads:
        for filename in filenames:
            p=Path(filename)
            same_name=p.name.casefold()==Path(item['file']).name.casefold()
            same_hash=p.is_file() and p.stat().st_size==item['bytes'] and hashlib.sha256(p.read_bytes()).hexdigest()==item['sha256']
            if same_name or same_hash:
                item['matches'].append(dict(asset=asset.get_path_name(),source=filename,identicalSource=same_hash,seconds=asset.get_play_length()))
report=dict(existingAnimationCount=len(assets),downloads=downloads)
(root/'tmp/downloaded-animation-audit.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestAnimationAudit] '+json.dumps(dict(existingAnimationCount=len(assets),downloadCount=len(downloads),matchedFiles=sum(bool(x['matches']) for x in downloads))))
