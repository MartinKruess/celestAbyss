"""Rebuild contact sheets, 24 retained images per page, with stable review numbers."""
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps

root = Path(__file__).resolve().parents[1] / 'SkillImages'
records = json.loads((root / 'Unzugeordnet/inventory.json').read_text(encoding='utf-8-sig'))['images']
font = ImageFont.truetype('C:/Windows/Fonts/arial.ttf', 14)
name_font = ImageFont.truetype('C:/Windows/Fonts/arial.ttf', 15)
source_font = ImageFont.truetype('C:/Windows/Fonts/arial.ttf', 12)
catalog = {s['nr']:s['skillName_de'] for s in json.loads((root.parent/'data/skills.json').read_text(encoding='utf-8-sig'))}
def image_path(record):
    return root / record.get('folder','Unzugeordnet') / record['file']

def image_label(record):
    if record.get('skillName'):
        return f"{record['reviewNumber']:03d}  {record['skillName']}"
    return f"{record['reviewNumber']:03d}  {Path(record['source']).stem} / {record['position']:02d}"

retained = [r for r in records if r['status'] != 'deleted']
for start in range(0, len(retained), 24):
    group = retained[start:start+24]
    sheet = Image.new('RGB', (1200, 55+max(1, (len(group)+3)//4)*280), '#202020')
    draw = ImageDraw.Draw(sheet)
    draw.text((10,6), f'Skillbilder - Seite {start//24+1} | {len(retained)} Bilder | Bildnummern unveraendert', fill='white', font=name_font)
    draw.text((10,29), 'GRUEN: zugeordnet   GELB: Vorlage   GRAU: Alternative   BLAU: offen / noch verfuegbar', fill='#cccccc', font=font)
    for offset, record in enumerate(group):
        x, y = offset % 4*300, 55+offset // 4*280
        number = record['reviewNumber']
        with Image.open(image_path(record)) as icon:
            thumb = ImageOps.contain(icon.convert('RGB'), (290, 210))
            sheet.paste(thumb, (x+(300-thumb.width)//2, y))
        label = image_label(record)
        category=record.get('classification','unassigned')
        if category=='selected':
            status,color=f"ZUGEORDNET | Skill {record['skillNumber']:03d}",'#8de39d'
        elif category=='rework':
            status,color='VORLAGE | Stilpruefung / Ueberarbeitung','#f0cd76'
        elif category=='alternative':
            status,color='ALTERNATIVE | nicht ausgewaehlt','#bbbbbb'
        elif category=='provisional':
            status,color='VORLAEUFIG | noch nicht freigegeben','#91c9ff'
        else:
            status,color='OFFEN | noch verfuegbar','#91c9ff'
            if record.get('styleAssessment')=='boss_reserve':
                status='OFFEN | Bossreserve'
            candidates=record.get('candidateSkillNumbers',[])
            if len(candidates)==1:
                label=f"{number:03d}  Vorschlag: {catalog[candidates[0]]}"
        draw.text((x+5,y+213),label[:38],fill='white',font=name_font)
        draw.text((x+5,y+233),status,fill=color,font=font)
        source_label=f"{Path(record['source']).stem} / {record['position']:02d}"
        draw.text((x+5,y+253),source_label[:45],fill='#aaaaaa',font=source_font)
    sheet.save(root / f'einzelbilder-uebersicht-{start//24+1:02d}.jpg', quality=92)
    print(f'Page {start//24+1}: {len(group)} images; numbers: ' + ', '.join(str(r['reviewNumber']) for r in group))

for pattern in ('einzelbilder-uebersicht-*.jpg',):
    for old_page in root.glob(pattern):
        if int(old_page.stem.rsplit('-', 1)[1]) > (len(retained)+23)//24:
            old_page.unlink()

# Rebuild every style-review sheet too; those must never retain deleted images.
style_groups = [
    ('Deutliche Stilabweichung', 'stilpruefung-deutlich', {6,20,28,14,82,32,35,69,75,37,50,56,62,67,73,80,90}),
    ('Grenzfall', 'stilpruefung-grenzfaelle', {1,9,16,26,31,41,43,48,54,55,60,61,78,81,83,86,87,88,91,92}),
]
heading_font = ImageFont.truetype('C:/Windows/Fonts/arial.ttf', 20)
label_font = ImageFont.truetype('C:/Windows/Fonts/arial.ttf', 16)
for title, prefix, numbers in style_groups:
    group = sorted([r for r in records if r['reviewNumber'] in numbers and r['status'] not in ('deleted','selected')], key=lambda r:r['reviewNumber'])
    generated = set()
    for start in range(0, len(group), 12):
        page = group[start:start+12]
        sheet = Image.new('RGB', (1200, 40+((len(page)+3)//4)*310), '#202020')
        draw = ImageDraw.Draw(sheet)
        draw.text((10,8), title+' - verbleibende Varianten', fill='white', font=heading_font)
        for offset, record in enumerate(page):
            x, y = offset%4*300, 40+offset//4*310
            with Image.open(image_path(record)) as icon:
                thumb = ImageOps.contain(icon.convert('RGB'), (290,275))
                sheet.paste(thumb, (x+(300-thumb.width)//2,y))
            label = image_label(record)
            draw.text((x+8,y+280),label,fill='white',font=label_font)
        path = root/f'{prefix}-{start//12+1:02d}.jpg'
        sheet.save(path,quality=94)
        generated.add(path)
    for old_page in root.glob(f'{prefix}-*.jpg'):
        if old_page not in generated:
            old_page.unlink()
    print(f'{title}: {len(group)} remaining images; updated all pages.')

for prefix, group in [
    ('zugeordnete-bilder', [r for r in retained if r['status']=='selected']),
    ('offene-bilder', [r for r in retained if r['status']!='selected']),
]:
    generated=set()
    for start in range(0,len(group),24):
        page=group[start:start+24]
        sheet=Image.new('RGB',(1200,max(1,(len(page)+3)//4)*240),'#202020')
        draw=ImageDraw.Draw(sheet)
        for offset,record in enumerate(page):
            x,y=offset%4*300,offset//4*240
            with Image.open(image_path(record)) as icon:
                thumb=ImageOps.contain(icon.convert('RGB'),(290,210))
                sheet.paste(thumb,(x+(300-thumb.width)//2,y))
            draw.text((x+5,y+213),image_label(record)[:40],fill='white',font=font)
        path=root/f'{prefix}-{start//24+1:02d}.jpg'
        sheet.save(path,quality=94)
        generated.add(path)
    for old_page in root.glob(f'{prefix}-*.jpg'):
        if old_page not in generated:
            old_page.unlink()
    print(f'{prefix}: {len(group)} images.')
