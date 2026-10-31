"""Package real Unreal renders as review animations; does not synthesize VFX."""
import sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tmp/healing-preview-tools'))
from PIL import Image,ImageOps,ImageDraw
out=root/'tmp/healing-visuals-v3'
for label,count,step in [('healing',21,40),('recovery',30,100)]:
    frames=[]
    for i in range(count):
        with Image.open(out/f'{label}-{i:03d}.png') as im:
            im=im.convert('RGB');im.thumbnail((800,667));frames.append(im.copy())
    durations=[step]*count
    if label=='healing':durations[-1]=1000
    frames[0].save(out/f'{label}.gif',save_all=True,append_images=frames[1:],duration=durations,loop=0,optimize=False,disposal=2)
palette=Image.new('RGB',(1200,400),(18,20,22))
for i,name in enumerate(['healing-004','divine-peak','aurora-peak']):
    with Image.open(out/(name+'.png')) as im:
        im=ImageOps.fit(im.convert('RGB'),(400,400));palette.paste(im,(i*400,0))
palette.save(out/'healing-palette.png')
print('Packaged two real-time effect draft animations and palette comparison.')
