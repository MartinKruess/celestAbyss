"""Single source of truth for image decisions; all older indexes are generated views."""
import argparse
import hashlib
import html
import json
import subprocess
import sys
import shutil
import re
import unicodedata
import os
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGES = ROOT / 'SkillImages'
REGISTRY = IMAGES / 'registry.json'


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def write(path, value):
    body = json.dumps(value, ensure_ascii=False, indent=2) + '\n'
    if not path.exists() or path.read_text(encoding='utf-8-sig') != body:
        path.write_text(body, encoding='utf-8')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def migrate():
    assert not REGISTRY.exists(), 'Registry already exists; do not remigrate stale lists'
    inventory = read(IMAGES / 'Unzugeordnet/inventory.json')
    decisions = read(IMAGES / 'assignment-decisions.json')['decisions']
    index = read(IMAGES / 'skill-image-index.json')['skills']
    corrections = read(IMAGES / 'image-availability-corrections.json')
    assets = {}
    for record in inventory['images']:
        if record['status'] == 'deleted':
            continue
        path = IMAGES / record.get('folder', 'Unzugeordnet') / record['file']
        key = digest(path)
        assert key == record['sha256'].lower()
        assets.setdefault(key, dict(path=path.relative_to(ROOT).as_posix(), locations=[]))
    skills = {}
    by_review = {r['reviewNumber']: r for r in inventory['images']}
    for s in index:
        selected = s['selectedImage']
        skills[str(s['nr'])] = dict(selectedImageId=by_review[selected['reviewNumber']]['sha256'].lower() if selected else None,
                                    legacyImages=s['legacyDrafts'], explicitlyMissing=False)
        for path in s['legacyDrafts']:
            p = ROOT / path
            if p.exists(): assets.setdefault(digest(p), dict(path=path, locations=[]))
    value = dict(version=1, scope='Authoritative image decisions. Unreal assets, reports and compatibility files are generated. No assignment inferred from filenames.',
                 sourceRoots=['SkillImages', 'unreal/UI/Icons/Skills', 'C:/Users/Nitram-PC/Downloads/skills'],
                 skills=skills, images=assets, reviewedDecisions=decisions, reviewedInventory=inventory,
                 userEvidence={k: corrections[k] for k in ['confirmedExistingByUser', 'possiblyExistingByUser']})
    write(REGISTRY, value)


def sync_sources(value):
    found = {}
    for raw in value['sourceRoots']:
        base = Path(raw) if Path(raw).is_absolute() else ROOT / raw
        if not base.exists():
            continue
        for path in sorted(base.rglob('*')):
            if path.suffix.lower() not in {'.png', '.jpg', '.jpeg', '.webp'} or not path.is_file():
                continue
            # Generated contact sheets are reports, not independent artwork.
            if path.parent == IMAGES and path.suffix.lower() == '.jpg':
                continue
            key = digest(path)
            location = path.relative_to(ROOT).as_posix() if path.is_relative_to(ROOT) else path.as_posix()
            found.setdefault(key, []).append(location)
    for key, paths in found.items():
        value['images'].setdefault(key, dict(path=paths[0], locations=[]))
        value['images'][key]['locations'] = sorted(set(paths))
    for key, asset in value['images'].items():
        if key not in found:
            asset['locations'] = []
        path = Path(asset['path'])
        current = path if path.is_absolute() else ROOT / path
        if not current.exists() and asset['locations']:
            asset['path'] = asset['locations'][0]
    write(REGISTRY, value)


def validate(value):
    catalog = read(ROOT / 'data/skills.json')
    assert set(value['skills']) == {str(s['nr']) for s in catalog}, 'Catalog changed: reconcile registry explicitly'
    records = {r['reviewNumber']: r for r in value['reviewedInventory']['images'] if r['status'] != 'deleted'}
    decisions = value['reviewedDecisions']
    assert len({d['reviewNumber'] for d in decisions}) == len(decisions)
    assert set(records) == {d['reviewNumber'] for d in decisions}
    selected = {}
    for d in decisions:
        r = records[d['reviewNumber']]
        p = IMAGES / r.get('folder', 'Unzugeordnet') / r['file']
        assert digest(p) == r['sha256'].lower(), f'Missing or changed retained image: {p}'
        if d['category'] == 'selected':
            nr = str(d['skillNumber'])
            assert nr not in selected
            selected[nr] = r['sha256'].lower()
    for nr, s in value['skills'].items():
        assert s['selectedImageId'] == selected.get(nr), f'Conflicting registry selection for skill {nr}'
        assert not (s['explicitlyMissing'] and (s['selectedImageId'] or s['legacyImages'])), f'Contradictory missing decision: {nr}'
    return catalog


def compatibility(value):
    write(IMAGES / 'assignment-decisions.json', dict(generatedFrom='SkillImages/registry.json; do not edit', decisions=value['reviewedDecisions']))
    write(IMAGES / 'Unzugeordnet/inventory.json', {**value['reviewedInventory'], 'generatedFrom':'SkillImages/registry.json; do not edit'})
    write(IMAGES / 'image-availability-corrections.json', dict(generatedFrom='SkillImages/registry.json; do not edit', **value['userEvidence']))


def select_image(value, number, filename, reason):
    """Apply an explicit selection, retaining old selections as alternatives."""
    catalog={s['nr']:s for s in read(ROOT/'data/skills.json')}
    assert number in catalog
    source=Path(filename).resolve()
    assert source.is_file() and source.suffix.lower()=='.png', 'Select an existing original PNG'
    key=digest(source)
    records=value['reviewedInventory']['images']
    decisions=value['reviewedDecisions']
    matching=[r for r in records if r['status']!='deleted' and r['sha256'].lower()==key and r.get('skillNumber') in (None,number)]
    if matching:
        record=matching[0]
    else:
        review=max(r['reviewNumber'] for r in records)+1
        name=catalog[number]['skillName_de']
        for a,b in [('ä','ae'),('ö','oe'),('ü','ue'),('ß','ss')]: name=name.replace(a,b)
        slug=re.sub(r'[^a-z0-9]+','-',unicodedata.normalize('NFKD',name).encode('ascii','ignore').decode().lower()).strip('-')
        folder=IMAGES/'Skills'/f'{number:03d}-{slug}'
        target=folder/f'{number:03d}-{slug}__bild-{review:03d}.png'
        assert target.resolve().is_relative_to(IMAGES.resolve())
        assert not target.exists()
        folder.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(source,target)
        record=dict(reviewNumber=review,file=target.name,folder=folder.relative_to(IMAGES).as_posix(),source=source.as_posix(),
                    sha256=key,sourceSha256=key,position=1,status='selected',skillNumber=number,candidateSkillNumbers=[])
        records.append(record)
    for d in decisions:
        if d['category']=='selected' and d.get('skillNumber')==number and d['reviewNumber']!=record['reviewNumber']:
            d['category']='alternative'
            old=next(r for r in records if r['reviewNumber']==d['reviewNumber'])
            old.update(classification='alternative',status='unassigned',reviewDecision='alternative')
    decision=next((d for d in decisions if d['reviewNumber']==record['reviewNumber']),None)
    if decision is None:
        decision=dict(reviewNumber=record['reviewNumber'])
        decisions.append(decision)
    decision.update(category='selected',skillNumber=number,reason=reason,candidateSkillNumbers=[])
    record.update(classification='selected',status='selected',reviewDecision='selected',skillNumber=number,
                  skillName=catalog[number]['skillName_de'],assignmentReason=reason,candidateSkillNumbers=[])
    path=(IMAGES/record.get('folder','Unzugeordnet')/record['file']).relative_to(ROOT).as_posix()
    value['images'].setdefault(key,dict(path=path,locations=[]))
    value['skills'][str(number)].update(selectedImageId=key,explicitlyMissing=False)
    validate(value)
    write(REGISTRY,value)


def report(value, catalog):
    index = {s['nr']: s for s in read(IMAGES / 'skill-image-index.json')['skills']}
    labels = {'installed':'Installierte Bilder', 'pending':'Importe offen', 'open':'Zuordnung offen'}
    rows, counts = [], Counter()
    names = {'passive':'Passive', 'selfBuff':'Selbstbuffs', 'buff':'Buffs', 'skill':'Aktive', 'movement':'Aktive'}
    for s in catalog:
        nr = s['nr']; current = index[nr]; record = value['skills'][str(nr)]
        status = current['installationStatus'] if record['selectedImageId'] else 'open'
        counts[status] += 1
        previews = []
        if record['selectedImageId']:
            previews.append(('Ausgewählt', value['images'][record['selectedImageId']]['path']))
        previews += [('Ältere Zuordnung – keine neue Stilfreigabe', p) for p in record['legacyImages']]
        previews += [('Vorlage / Alternative', d['path']) for d in current['draftImages']]
        candidate_numbers = current['uncertainCandidateNumbers']
        for r in value['reviewedInventory']['images']:
            if r['reviewNumber'] in candidate_numbers and r['status'] != 'deleted':
                previews.append(('Kandidat '+str(r['reviewNumber']), (Path('SkillImages') / r.get('folder','Unzugeordnet') / r['file']).as_posix()))
        # One underlying picture must not appear twice under different roles.
        unique=[]; seen=set()
        for label,raw in previews:
            p=Path(raw); p=p if p.is_absolute() else ROOT/p
            key=digest(p)
            if key not in seen:
                unique.append((label,raw)); seen.add(key)
        previews=unique
        description = ' '.join(s.get('description_de', '').split())
        # Keep the catalog wording; omit repetitive introductory text from the preview.
        brief = description.removeprefix('Dauerhafter Attributanteil: ')
        brief = brief.replace('Dieser Anteil gilt ständig, unabhängig von zusätzlichen Auslöseeffekten. ', '')
        sentences = re.split(r'(?<=[.!?])\s+(?=[A-ZÄÖÜ])', brief)
        brief = ' '.join(sentences[:3])
        if len(brief) > 480:
            brief = brief[:477].rsplit(' ', 1)[0] + '…'
        rows.append(dict(number=nr, name=s['skillName_de'], category=names[s['type']], assigned=bool(s.get('charClass')),
                         description=description, shortDescription=brief,
                         status=status, statusLabel=labels[status], evidence=current['availabilityReview'], previews=previews, selectionNote=record.get('selectionNote','')))
    write(IMAGES / 'status.json', dict(generatedFrom='SkillImages/registry.json', counts=dict(counts), skills=rows))
    lines=['VERBINDLICHER SKILLBILD-STATUS', '', 'Quelle: SkillImages/registry.json. Keine Zuordnung aus Dateinamen abgeleitet.',
           'Ungeklärt ist kein Auftrag, ein Bild neu zu erstellen. Auch vorhandene, noch nicht zugeordnete Bilder sind zentral erfasst.', '',
           *[f'{labels[k]}: {counts[k]}' for k in labels], '', 'NR | SKILL | KATEGORIE | STATUS | KLASSE']
    lines += [f'{s["number"]:03d} | {s["name"]} | {s["category"]} | {s["statusLabel"]} | '+('zugeordnet' if s['assigned'] else 'keine Klassenzuordnung') for s in rows]
    (IMAGES / 'Listen/status-aller-skills.txt').write_text('\n'.join(lines)+'\n', encoding='utf-8')
    e=html.escape
    # The image work page excludes unused reserve skills without an image.
    # Keep the full catalog and authoritative inventory reports above unchanged.
    visible_rows = [s for s in rows if s['assigned'] or s['status'] != 'open']
    visible_counts = Counter(s['status'] for s in visible_rows)
    preview_paths=set()
    for s in visible_rows:
        for _,raw in s['previews']:
            p=Path(raw); preview_paths.add(str(p if p.is_absolute() else ROOT/p))
    runtime=Path(os.environ.get('CELEST_IMAGE_PYTHON',str(Path(os.environ.get('USERPROFILE',str(Path.home())))/'.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe')))
    thumbnail_result=subprocess.run([str(runtime),str(Path(__file__).with_name('skillImageThumbnails.py'))],
                                    input=json.dumps(sorted(preview_paths)),text=True,encoding='utf-8',capture_output=True,check=True)
    thumbnails=json.loads(thumbnail_result.stdout)
    cards=[]
    for s in visible_rows:
        pictures=[]; references=[]; candidate_count=0; variant_count=0
        for label,raw in s['previews']:
            p=Path(raw); p=p if p.is_absolute() else ROOT/p
            figure=f'<figure><a href="{e(p.as_uri())}"><img alt="{e(s["name"]+": "+label)}" loading="lazy" src="{thumbnails[str(p)]}"></a><figcaption>{e(label)}</figcaption></figure>'
            if label=='Ausgewählt':pictures.append(figure)
            else:
                references.append(figure)
                if label.startswith('Kandidat'):candidate_count+=1
                else:variant_count+=1
        details=(f'<details><summary>{variant_count} Varianten/Vorlagen · {candidate_count} ungeklärte Kandidaten</summary><p>Kandidaten sind keine bestätigten Bildzuordnungen zu diesem Skill.</p><div class="pictures">'+''.join(references)+'</div></details>') if references else ''
        effect = ''
        if s['status'] != 'installed' and s['description']:
            effect = '<p class="effect"><strong>Wirkung:</strong> '+e(s['shortDescription'])+'</p>'
            if s['shortDescription'] != s['description']:
                effect += '<details><summary>Vollständige Skillbeschreibung</summary><p>'+e(s['description'])+'</p></details>'
        cards.append(f'<article data-selected="{str(bool(s["previews"] and s["previews"][0][0]=="Ausgewählt")).lower()}" data-category="{e(s["category"])}" data-status="{s["status"]}" data-search="{e(str(s["number"])+" "+s["name"].lower())}"><h2>{s["number"]:03d} · {e(s["name"])}</h2><p>{e(s["category"])} · {e(s["statusLabel"])}</p><p>{"Klasse zugeordnet" if s["assigned"] else "Keine Klassenzuordnung"}</p><p>{"1 fest zugeordnetes Bild" if pictures else "Kein fest zugeordnetes Bild"}</p><div class="pictures">'+''.join(pictures)+'</div>'+('<p>'+e(s['selectionNote'])+'</p>' if s['selectionNote'] else '')+details+('<p>Bild vorhanden laut Nutzer; konkrete Datei noch abgleichen.</p>' if s['evidence']=='existing-confirmed-by-user' and not pictures else '')+'</article>')
        cards[-1] = cards[-1].replace('<div class="pictures">', effect+'<div class="pictures">', 1)
    summary=' · '.join(f'{labels[k]}: {visible_counts[k]}' for k in labels)
    document='''<!doctype html><html lang="de"><meta charset="utf-8"><title>Skillbilder – verbindlicher Status</title><style>body{background:#171b24;color:#eee;font:16px system-ui;margin:28px}header{position:sticky;top:0;background:#171b24;padding:12px 0}input,select{padding:10px;margin:4px;background:#293142;color:white;border:1px solid #64748b}main{display:grid;grid-template-columns:repeat(auto-fill,minmax(360px,1fr));gap:16px}article{padding:18px;background:#242c3a;border-radius:8px}h2{font-size:20px}.pictures{display:flex;flex-wrap:wrap;gap:10px}figure{margin:0;width:145px}img{width:145px;height:145px;object-fit:contain}figcaption{font-size:12px;color:#cbd5e1}[hidden]{display:none}</style><header><h1>Skillbilder</h1><p>Installierte Bilder sind in Unreal zugeordnet. Importe offen: Bild ausgewählt, Übernahme in Unreal steht aus. Offene Skills ohne Bilder: noch kein Bild ausgewählt.</p><p>SUMMARY</p><input id="search" placeholder="Skillname oder Nummer"><select id="category"><option value="">Alle Kategorien</option><option>Aktive</option><option>Buffs</option><option>Selbstbuffs</option><option>Passive</option></select><select id="status"><option value="">Alle Zustände</option>OPTIONS</select><span id="count"></span></header><main>CARDS</main><script>const search=document.getElementById('search'),category=document.getElementById('category'),statusFilter=document.getElementById('status');function filter(){let n=0;document.querySelectorAll('article').forEach(a=>{a.hidden=!(a.dataset.search.includes(search.value.toLowerCase())&&(!category.value||a.dataset.category===category.value)&&(!statusFilter.value||a.dataset.status===statusFilter.value));if(!a.hidden)n++});document.getElementById('count').textContent=n+' Skills'}document.querySelectorAll('input,select').forEach(x=>x.addEventListener('input',filter));filter()</script></html>'''
    document=document.replace('SUMMARY',e(summary)).replace('OPTIONS',''.join(f'<option value="{k}">{e(v)}</option>' for k,v in labels.items())).replace('CARDS',''.join(cards))
    document=document.replace('Offene Skills ohne Bilder: noch kein Bild ausgewählt.', 'Zuordnung offen: noch keine feste Auswahl. Vorhandene Quellen, Kandidaten und ältere Bilder darunter prüfen; dies bedeutet nicht automatisch, dass ein neues Bild erstellt werden muss.')
    if len(visible_rows) != len(rows):
        document=document.replace('<input id="search"', f'<p>{len(rows)-len(visible_rows)} Reserve-Skills ohne Klassenzuordnung und ohne ausgewähltes Bild sind hier ausgeblendet.</p><input id="search"')
    (IMAGES/'status.html').write_text(document,encoding='utf-8')
    print(json.dumps(dict(counts),ensure_ascii=False))


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--migrate',action='store_true')
    parser.add_argument('--refresh-sources',action='store_true')
    parser.add_argument('--select',nargs=2,metavar=('SKILL_NUMBER','PNG_PATH'))
    parser.add_argument('--reason')
    args=parser.parse_args()
    if args.migrate: migrate()
    value=read(REGISTRY)
    if args.select:
        if not args.reason: parser.error('--select requires the explicit selection reason via --reason')
        select_image(value,int(args.select[0]),args.select[1],args.reason)
    if args.refresh_sources: sync_sources(value)
    catalog=validate(value)
    compatibility(value)
    subprocess.run([sys.executable,str(ROOT/'scripts/exportUnrealSkillIcons.py')],cwd=ROOT,check=True)
    subprocess.run([sys.executable,str(ROOT/'scripts/auditSkillImages.py')],cwd=ROOT,check=True,stdout=subprocess.DEVNULL)
    report(value,catalog)


if __name__=='__main__':
    main()
