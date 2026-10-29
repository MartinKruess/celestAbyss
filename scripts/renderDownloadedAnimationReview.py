"""Arrange actual Unreal screenshots into labelled review sheets."""
import json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
entries=json.loads((root/'tmp/downloaded-animation-retarget.json').read_text())
output=root/'tmp/downloaded-animation-sheets';output.mkdir(exist_ok=True)
font=ImageFont.truetype('C:/Windows/Fonts/arial.ttf',18)
for i,entry in enumerate(entries):
    files=sorted((root/'tmp/downloaded-animation-frames').glob(f'{i:02d}-*.png'))
    assert len(files)>=6, f'Missing review frames for {entry["asset"]}'
    rows=(len(files)+2)//3
    sheet=Image.new('RGB',(1200,rows*325+55),'#202428');draw=ImageDraw.Draw(sheet)
    label=entry['asset'].split('.')[-1].removeprefix('A_Download_').replace('_Anim_mixamo_com','').replace('_mixamo_com','')
    draw.text((15,15),f'{i+1:02d} {label} | {entry["seconds"]:.2f} s | 60 fps',font=font,fill='white')
    for j,file in enumerate(files):
        x=(j%3)*400;y=55+(j//3)*325
        with Image.open(file) as image:sheet.paste(image.resize((400,300)),(x,y))
        caption=['0 %','20 %','40 %','60 %','80 %','Ende','Seite 40 %','Seite 60 %','Oben 40 %'][j]
        draw.text((x+10,y+302),caption,font=font,fill='white')
    sheet.save(output/f'{i:02d}-{label}.jpg',quality=90)
print(f'{len(entries)} review sheets rendered.')
