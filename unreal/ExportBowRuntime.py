import runpy,json
from pathlib import Path
root=Path('D:/Projects/celestAbyss')
r=runpy.run_path(str(root/'unreal/GestureRig.py'))
data=json.loads((root/'tmp/bow-reference-work.json').read_text())
lines=['#pragma once','// Generated from the reviewed bow poses, 2026-11-02. Cosmetic only.','namespace CelestBowPose {']
for state in ['Prepare','Fight']:
    item=data[state]
    c=r['components'](item['pose'])
    relative=r['qmul'](r['inv'](c['hand_l']['q']),item['bowq'])
    q=','.join(format(x,'.12g') for x in relative)
    lines.append('inline FQuat '+state+'Rotation(){return FQuat('+q+');}')
    lines.append('inline constexpr float '+state+'Draw='+format(item['draw'],'.9f')+'f;')
lines.append('inline FVector Palm(){return FVector(7.520928,-2.529256,-0.000026);}')
lines.append('}')
(root/'unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestBowPose.h').write_text('\n'.join(lines)+'\n')
