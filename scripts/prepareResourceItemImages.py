"""Copy approved originals unchanged; record dimensions, alpha and item assignments."""
from pathlib import Path
from PIL import Image
import argparse,hashlib,json,shutil

ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--downloads',type=Path,default=Path.home()/'Downloads')
args=parser.parse_args()
# Canonical filenames, existing catalog names and optional runtime-only keys.
PLAN=[
 ('ghostroseextract.png','ghost-rose-extract','Ghost Rose Extract',None),
 ('ghostrose.png','ghost-rose','Ghost Rose',None),
 ('Leuchtende Morgenblüte mit goldenen Akzenten-2.png','dawn-petal','Dawn Petal',None),
 ('Magische Dämmerblüte mit leuchtenden Staubgefäßen-1.png','duskbloom','Duskbloom',None),
 ('Leuchtende Phönixfeder in Flammen-3.png','phoenix-feather','Phoenix Feath',None),
 ('Irisierende Drachen-Schuppen-2.png','dragon-scales',None,None),
 ('Glühender Drachzahn mit Feuerrissen-1.png','dragon-tooth',"Dragon's Tooth",None),
 ('Realistische Schneeglöckchen mit Tautropfen-5.png','snowdrop','Snowdrop',None),
 ('Leuchtende schwarze Schattenlilie-4.png','shadow-lily','Shadow Lily',None),
 ('Magische Kräuterpflanze mit violetten Blüten-3.png','shadow-herb','Shadow Herb',None),
 ('Blutdistel mit purpurroten Blüten-2.png','blood-thistle','Blood Thistle',None),
 ('Leuchtende Fantasy-Mandrake mit violetten Adern-1.png','mandrake-root','Mandrake Root',None),
 ('Leuchtende Blüte der Morgendämmerung.png','dawn-petal-alternative',None,None),
 ('rawsteak.png','raw-meat','Fleisch','test-pet-meat'),
 ('ironore.png','iron-ore','Iron Ore',None),
 ('giftpilz.png','poison-mushroom','Giftpilz','poison-mushroom'),
 ('beeren.png','berries','Beeren','berries'),
]
manifest=json.loads((ROOT/'data/item-images.json').read_text(encoding='utf-8'))
report=[]
for original,stem,item,runtime in PLAN:
    source=args.downloads/original
    target=ROOT/'ItemImages/Originals'/f'{stem}.png'
    digest=hashlib.sha256(source.read_bytes()).hexdigest()
    if target.exists() and hashlib.sha256(target.read_bytes()).hexdigest()!=digest:
        raise RuntimeError(f'Refusing to overwrite a different original: {target}')
    shutil.copyfile(source,target)
    with Image.open(target) as image:
        alpha=image.convert('RGBA').getchannel('A');hist=alpha.histogram();pixels=image.width*image.height
        audit=dict(source=target.relative_to(ROOT).as_posix(),originalFilename=original,sha256=digest,
            width=image.width,height=image.height,alphaRange=list(alpha.getextrema()),square=image.width==image.height,
            fullyTransparentPercent=round(hist[0]*100/pixels,2),alphaAtLeast250Percent=round(sum(hist[250:])*100/pixels,2))
    audit['review']='background-remnants' if stem in ['dragon-scales','dawn-petal-alternative'] else 'usable-original'
    report.append(audit)
    if not any(asset['source']==audit['source'] for asset in manifest['assets']):
        manifest['assets'].append({key:audit[key] for key in ['source','sha256','width','height','alphaRange']})
    if item:
        entry=dict(itemName=item,source=audit['source'])
        if runtime:entry['runtimeKey']=runtime
        previous=next((e for e in manifest['assignments'] if e['itemName']==item),None)
        if previous and previous!=entry:raise RuntimeError(f'Existing assignment differs: {item}')
        if not previous:manifest['assignments'].append(entry)
manifest['retainedAlternatives']=[
 dict(source='ItemImages/Originals/dragon-scales.png',reason='Helle Hintergrundreste; kein eindeutig passendes Material im bestehenden Katalog.'),
 dict(source='ItemImages/Originals/dawn-petal-alternative.png',itemName='Dawn Petal',reason='Alternative mit hellen Hintergrundresten; goldene Morgenblüte ist ausgewählt.')]
(ROOT/'data/item-images.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
(ROOT/'ItemImages/resource-audit-20261119.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
runtime_path=ROOT/'data/runtime-item-definitions.json'
catalog=json.loads(runtime_path.read_text(encoding='utf-8'))
for entry in catalog['items']:
    stem={'test-pet-meat':'raw-meat','iron-ore':'iron-ore','poison-mushroom':'poison-mushroom','berries':'berries'}.get(entry['key'])
    if stem:entry['thumbnail']=f'ItemImages/Originals/{stem}.png'
# Preserve the existing hand-formatted catalog except for these four thumbnails.
raw=runtime_path.read_text(encoding='utf-8')
for item in catalog['items']:
    if item['key'] not in ['test-pet-meat','iron-ore','poison-mushroom','berries']:continue
    import re
    pattern=r'(\{"key": "'+re.escape(item['key'])+r'"[^\n]*)(\},)'
    def append_thumbnail(match):
        line=match.group(1)
        line=re.sub(r', "thumbnail": "[^"]*"','',line)
        return line+', "thumbnail": '+json.dumps(item['thumbnail'])+match.group(2)
    raw,count=re.subn(pattern,append_thumbnail,raw)
    if count!=1:raise RuntimeError('Unexpected runtime catalog layout: '+item['key'])
runtime_path.write_text(raw,encoding='utf-8')
print(f'{len(report)} originals retained; {sum(not row["square"] for row in report)} non-square; all have alpha: '+str(all(row['alphaRange']==[0,255] for row in report)))
