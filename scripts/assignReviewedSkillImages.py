"""Apply reviewed icon decisions and generate complete catalogue coverage reports."""
import argparse
import hashlib
import json
import re
import shutil
import unicodedata
from collections import Counter
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
ROOT = PROJECT / 'SkillImages'


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def slug(name):
    for a,b in [('ä','ae'),('ö','oe'),('ü','ue'),('Ä','Ae'),('Ö','Oe'),('Ü','Ue'),('ß','ss')]:
        name = name.replace(a,b)
    name = unicodedata.normalize('NFKD',name).encode('ascii','ignore').decode().lower()
    return re.sub(r'[^a-z0-9]+','-',name).strip('-')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def image_path(record):
    return ROOT / record.get('folder','Unzugeordnet') / record['file']


def write_json(path, value):
    path.write_text(json.dumps(value,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--apply',action='store_true')
    args = parser.parse_args()
    skills = read(PROJECT/'data/skills.json')
    catalog = {s['nr']:s for s in skills}
    inventory_path = ROOT/'Unzugeordnet/inventory.json'
    inventory = read(inventory_path)
    records = {r['reviewNumber']:r for r in inventory['images']}
    decisions = read(ROOT/'assignment-decisions.json')['decisions']
    assert len({d['reviewNumber'] for d in decisions}) == len(decisions)
    assert {d['reviewNumber'] for d in decisions} == {n for n,r in records.items() if r['status']!='deleted'}
    chosen_skills = [d['skillNumber'] for d in decisions if d['category']=='selected']
    assert len(set(chosen_skills)) == len(chosen_skills), 'Multiple selected images for one skill'
    operations = []
    for decision in decisions:
        record = records[decision['reviewNumber']]
        original = image_path(record)
        assert original.is_file() and digest(original)==record['sha256'], f'Changed or missing image {record["reviewNumber"]}'
        nr = decision.get('skillNumber')
        for candidate in decision.get('candidateSkillNumbers',[]):
            assert candidate in catalog
        if nr is not None:
            assert nr in catalog
            stem = f'{nr:03d}-{slug(catalog[nr]["skillName_de"])}'
            filename = f'{stem}__bild-{record["reviewNumber"]:03d}.png'
            folder = f'Skills/{stem}' if decision['category']=='selected' else 'Unzugeordnet'
        else:
            filename = record['file']
            folder = 'Unzugeordnet'
        target = ROOT/folder/filename
        assert target.resolve().is_relative_to(ROOT.resolve())
        assert original.resolve().is_relative_to(ROOT.resolve())
        assert target==original or not target.exists(), f'Output exists: {target}'
        operations.append((decision,record,original,target,folder,filename))
    print('Prepared: '+str(Counter(d['category'] for d in decisions)))
    for decision,record,original,target,folder,filename in operations:
        print(f'{record["reviewNumber"]:03d}: {decision["category"]} -> {target.relative_to(ROOT)}')
    if not args.apply:
        return
    for decision,record,original,target,folder,filename in operations:
        if target!=original:
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.move(str(original),str(target))
        assert digest(target)==record['sha256']
        record.setdefault('originalCandidateFile',record['file'])
        record['file'] = filename
        record['folder'] = folder
        record['classification'] = decision['category']
        record['status'] = 'selected' if decision['category']=='selected' else 'unassigned'
        record['skillNumber'] = decision.get('skillNumber')
        record['reviewDecision'] = decision['category']
        record['assignmentReason'] = decision['reason']
        record['candidateSkillNumbers'] = decision.get('candidateSkillNumbers',[])
        if decision.get('skillNumber') is not None:
            record['skillName'] = catalog[decision['skillNumber']]['skillName_de']
        record['styleAssessment'] = decision.get('styleAssessment', 'accepted' if decision['category']=='selected' else 'review-or-rework')
    inventory['selectionStage'] = 'Current style selections, named rework references, and unresolved candidates; not imported into the game.'
    write_json(inventory_path,inventory)

    legacy = {}
    for manifest_path in sorted((PROJECT/'unreal/UI/Icons/Skills').glob('SpellSet*/icons.json')):
        for entry in read(manifest_path)['icons']:
            nr = entry.get('number')
            if nr in catalog:
                legacy.setdefault(nr,[]).append(str((manifest_path.parent/entry['file']).relative_to(PROJECT)).replace('\\','/'))
    index = []
    for skill in sorted(skills,key=lambda s:s['nr']):
        nr = skill['nr']
        assigned = [r for r in records.values() if r['status']!='deleted' and r.get('skillNumber')==nr]
        selected = [r for r in assigned if r.get('classification')=='selected']
        drafts = [r for r in assigned if r.get('classification') in ('rework','alternative','provisional')]
        candidates = [r['reviewNumber'] for r in records.values() if r['status']!='deleted' and nr in r.get('candidateSkillNumbers',[])]
        def link(r):
            return dict(reviewNumber=r['reviewNumber'],path=str(image_path(r).relative_to(PROJECT)).replace('\\','/'),reason=r['assignmentReason'])
        index.append(dict(nr=nr,name=skill['skillName_de'],type=skill['type'],classes=skill.get('charClass',[]),
                          status='selected' if selected else 'rework-reference' if drafts else 'missing',
                          selectedImage=link(selected[0]) if selected else None,
                          draftImages=[link(r) for r in drafts],uncertainCandidateNumbers=candidates,
                          legacyDrafts=legacy.get(nr,[])))
    counts = Counter(d['category'] for d in decisions)
    selected_count = sum(s['status']=='selected' for s in index)
    installation_path=ROOT/'unreal-installation.json'
    installation=read(installation_path) if installation_path.exists() else {}
    installed={entry['number']:entry['sha256'] for entry in installation.get('icons',[])} if installation.get('nativeValidation')=='passed' else {}
    imported_count=sum(bool(s['selectedImage']) and installed.get(s['nr'])==digest(PROJECT/s['selectedImage']['path']) for s in index)
    summary = dict(totalSkills=len(index),selectedSkills=selected_count,coveragePercent=round(selected_count/len(index)*100,2),
                   missingSelectedImage=len(index)-selected_count,skillsWithOnlyReworkReferences=sum(s['status']=='rework-reference' for s in index),
                   imageCounts=dict(counts),legacyDraftSkillCount=len(legacy),unrealMappedSkills=imported_count,gameImported=imported_count==selected_count)
    write_json(ROOT/'skill-image-index.json',dict(scope='Reviewed new-style sources only. Legacy drafts are not counted as selected.',summary=summary,skills=index))
    reports = ROOT/'Listen'
    reports.mkdir(exist_ok=True)
    selected_lines = ['FEST ZUGEORDNETE SKILLBILDER', '', f'{selected_count} von {len(index)} Skills: {summary["coveragePercent"]} %.',
                      f'Ausgewählte Bilder liegen in SkillImages/Skills. Davon {imported_count} im Unreal-Projekt installiert und nativ geprüft.', '',
                      'Skillnr | Skill | Bildnr | Datei', '']
    for s in index:
        if s['selectedImage']:
            r=s['selectedImage']
            selected_lines.append(f'{s["nr"]:03d} | {s["name"]} | {r["reviewNumber"]:03d} | {r["path"]}')
    (reports/'zugeordnete-skills.txt').write_text('\n'.join(selected_lines)+'\n',encoding='utf-8')
    missing_lines = ['SKILLS OHNE AUSGEWAEHLTES BILD IM NEUEN STIL', '',
                     f'{len(index)-selected_count} von {len(index)} Skills fehlen noch als fertige Zuordnung.',
                     'Vorlagen und alte goldene SpellSet-Entwürfe zählen hier nicht als fertig.',
                     'Unsichere Kandidaten sind Vorschläge, keine Zuordnungen.', '']
    for heading,subset in [
        ('ERKENNBARE VORLAGE VORHANDEN, NOCH NICHT FERTIG',[s for s in index if s['status']=='rework-reference']),
        ('KEIN AUSGEWAEHLTES BILD UND KEINE FEST ZUGEORDNETE NEUE VORLAGE',[s for s in index if s['status']=='missing'])]:
        missing_lines.extend([heading,f'{len(subset)} Skills',''])
        for s in subset:
            details=[]
            if s['draftImages']:
                details.append('Vorlagen: '+', '.join(f'{r["reviewNumber"]:03d}' for r in s['draftImages']))
            if s['uncertainCandidateNumbers']:
                details.append('ungeklärte Kandidaten: '+', '.join(f'{n:03d}' for n in s['uncertainCandidateNumbers']))
            if s['legacyDrafts']:
                details.append('älterer SpellSet-Entwurf vorhanden')
            missing_lines.append(f'{s["nr"]:03d} | {s["name"]} | {s["type"]} | '+('; '.join(details) or 'kein zugeordneter Bildentwurf'))
        missing_lines.append('')
    (reports/'fehlende-skillbilder.txt').write_text('\n'.join(missing_lines)+'\n',encoding='utf-8')
    review_lines=['OFFENE BILDER UND VORLAGEN', '', 'Alle Bildnummern bleiben unverändert. Keine stillschweigende Zuordnung bei mehreren plausiblen Skills.', '']
    for category,label in [('provisional','VORLAEUFIGE ZUORDNUNGEN'),('rework','SKILL ERKANNT, STILPRUEFUNG ODER UEBERARBEITUNG'),('alternative','ALTERNATIVEN ZU BEREITS AUSGEWAEHLTEN BILDERN'),('unassigned','ZUORDNUNG OFFEN')]:
        review_lines.extend([label,''])
        for d in decisions:
            if d['category']!=category:
                continue
            nr=d.get('skillNumber')
            names=f'{nr:03d} {catalog[nr]["skillName_de"]}' if nr is not None else ' / '.join(f'{n:03d} {catalog[n]["skillName_de"]}' for n in d.get('candidateSkillNumbers',[])) or 'kein Spieler-Skill festgelegt'
            review_lines.append(f'{d["reviewNumber"]:03d} | {names}\n    {d["reason"]}')
        review_lines.append('')
    (reports/'offene-bilder-und-vorlagen.txt').write_text('\n'.join(review_lines)+'\n',encoding='utf-8')
    summary_lines=['SKILLBILD ABDECKUNG', '',f'Katalog: {len(index)} Skills',f'Fest ausgewählt: {selected_count} ({summary["coveragePercent"]} %)',
                   f'Ohne ausgewähltes Bild: {len(index)-selected_count}',f'Davon mit benannter neuer Vorlage: {summary["skillsWithOnlyReworkReferences"]}', '',
                   f'Bilder: {counts["selected"]} ausgewählt, {counts["provisional"]} vorläufig zugeordnet, {counts["rework"]} zur Stilprüfung/Überarbeitung, {counts["alternative"]} Alternativen, {counts["unassigned"]} ungeklärt.',
                   'Pro Skill wird höchstens ein ausgewähltes Bild gezählt. Unsichere Kandidaten, Alternativen, alte Entwürfe und Bossreserven erhöhen die Abdeckung nicht.', '', 'TYP | GESAMT | BELEGT | FEHLEND']
    for kind in ['skill','selfBuff','buff','passive','movement']:
        subset=[s for s in index if s['type']==kind]
        covered=sum(s['status']=='selected' for s in subset)
        summary_lines.append(f'{kind} | {len(subset)} | {covered} | {len(subset)-covered}')
    summary_lines.extend(['',f'{imported_count} ausgewählte Icons im eigentlichen Unreal-Projekt installiert und nativ geladen. Skill Tree und Aktionsleiste verwenden dieselbe Zuordnung nach Skillnummer. Noch kein sichtbarer PIE-Durchgang.'])
    (reports/'abdeckung.txt').write_text('\n'.join(summary_lines)+'\n',encoding='utf-8')
    assert all(image_path(r).is_file() and digest(image_path(r))==r['sha256'] for r in records.values() if r['status']!='deleted')
    assert len(index)==len(catalog)
    print(json.dumps(summary,ensure_ascii=False))


if __name__=='__main__':
    main()
