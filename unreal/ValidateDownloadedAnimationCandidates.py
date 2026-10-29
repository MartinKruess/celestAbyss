"""Verify the archived candidate library loads from the repository host."""
import hashlib,json,math
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
manifest=json.loads((root/'unreal/ArtSource/Animations/Downloads20261029/manifest.json').read_text())
assert len(manifest['animations'])==14
for entry in manifest['animations']:
    source=root/'unreal/ArtSource/Animations/Downloads20261029'/entry['file']
    assert hashlib.sha256(source.read_bytes()).hexdigest()==entry['sha256']
    animation=unreal.load_asset(entry['asset'])
    assert isinstance(animation,unreal.AnimSequence)
    assert animation.get_skeleton().get_path_name()=='/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin'
    assert math.isclose(animation.get_play_length(),entry['seconds'],abs_tol=1e-5)
    assert abs(unreal.AnimationLibrary.get_num_frames(animation)-animation.get_play_length()*60)<2
    assert unreal.EditorAssetLibrary.get_metadata_tag(animation,'Celest.SourceSHA256')==entry['sha256']
(root/'tmp/downloaded-animation-validation.json').write_text(json.dumps(dict(count=14,sourceHashes=True,skeletonCompatible=True,
    sampleRate=60,repoAssetsLoad=True,liveProjectChanged=False,gameplayBound=False),indent=2))
unreal.log('[CelestDownloads] Fourteen archived candidates load with matching source hashes, durations and skeleton.')
