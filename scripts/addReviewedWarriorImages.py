"""Add the user's October 29 selections without modifying their original PNGs."""
import hashlib
import json
import shutil
from pathlib import Path
from PIL import Image

root=Path(__file__).resolve().parents[1]
if (root/'SkillImages/registry.json').exists():
    raise SystemExit('Historical migration disabled: update SkillImages/registry.json instead of generated compatibility lists.')
images=root/'SkillImages'
source_dir=Path('C:/Users/Nitram-PC/Downloads/skills/new')
inventory_path=images/'Unzugeordnet/inventory.json'
decisions_path=images/'assignment-decisions.json'
inventory=json.loads(inventory_path.read_text(encoding='utf-8-sig'))
decisions=json.loads(decisions_path.read_text(encoding='utf-8-sig'))
choices=[
 ('Krieger der fünf Kampfstile.png',5,'selected','User approved Adaption: central warrior and different combat styles.'),
 ('ChatGPT-Bild 29. Okt. 2026, 17_28_41.png',212,'selected','User approved Himmelsbrecher: warrior is the struck target; light impact and area shockwave.'),
 ('Berserker im roten Energiewirbel.png',161,'selected','User approved Energie der Wut: empowered body, clenched fists and warrior symbol.'),
 ('Blutfeuer des Berserkers.png',128,'selected','User approved Wutklinge: clear weapon swing and red energy.'),
 ('Berserker im roten Wirbelsturm.png',109,'rework','Sturm der Wut reference; user agreed to fewer opponents and fewer blood splashes before final selection.'),
 ('Barbarischer Axehieb mit glühenden Erdspalten.png',96,'selected','User identified and approved Schmetterschlag: twin axes impact the ground with radiating cracks.'),
]
for filename,number,category,reason in choices:
    source=source_dir/filename
    digest=hashlib.sha256(source.read_bytes()).hexdigest()
    existing=next((r for r in inventory['images'] if r.get('sha256')==digest and r.get('skillNumber')==number),None)
    if existing:
        print(f'Already recorded: {number} / {existing["reviewNumber"]}')
        continue
    selected=[d for d in decisions['decisions'] if d.get('skillNumber')==number and d['category']=='selected']
    assert category!='selected' or not selected, f'Already selected image for skill {number}; preserve previous choice.'
    original=images/'Quellen'/filename
    if original.exists():assert hashlib.sha256(original.read_bytes()).hexdigest()==digest
    else:shutil.copy2(source,original)
    nr=max(r['reviewNumber'] for r in inventory['images'])+1
    candidate=f'warrior-20261029-{number:03d}__{nr:03d}.png'
    target=images/'Unzugeordnet'/candidate
    assert not target.exists()
    shutil.copy2(source,target)
    with Image.open(source) as image:size=list(image.size)
    inventory['images'].append(dict(reviewNumber=nr,file=candidate,folder='Unzugeordnet',
        source='Quellen/'+filename,sourceSha256=digest,position=1,crop=[0,0,*size],padding=[0,0],size=size,
        method='Original single image copied unchanged',sha256=digest,status='unassigned',skillNumber=number))
    decisions['decisions'].append(dict(reviewNumber=nr,category=category,skillNumber=number,reason=reason))
    print(f'Added {nr}: skill {number} / {category}')
for path,data in [(inventory_path,inventory),(decisions_path,decisions)]:
    path.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
