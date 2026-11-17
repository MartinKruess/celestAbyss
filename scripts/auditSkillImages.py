"""Reconcile the entire catalog, reviewed sources and installed Unreal files, read-only.

Only generated audit reports are written; image decisions and assets are unchanged.
"""
import hashlib
import json
import re
from collections import Counter
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGES = ROOT / 'SkillImages'


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().lower()


def write(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def main():
    catalog = read(ROOT / 'data/skills.json')
    registry = read(IMAGES / 'registry.json')
    decisions = read(IMAGES / 'assignment-decisions.json')['decisions']
    inventory = read(IMAGES / 'Unzugeordnet/inventory.json')['images']
    installation = read(IMAGES / 'unreal-installation.json')
    project = Path(installation['projectRoot'])
    records = {r['reviewNumber']: r for r in inventory if r['status'] != 'deleted'}
    assert len({s['nr'] for s in catalog}) == len(catalog)
    assert len({d['reviewNumber'] for d in decisions}) == len(decisions)
    assert set(records) == {d['reviewNumber'] for d in decisions}
    assert {d['skillNumber'] for d in decisions if d.get('skillNumber') is not None} <= {s['nr'] for s in catalog}
    for r in records.values():
        assert sha(IMAGES / r.get('folder', 'Unzugeordnet') / r['file']) == r['sha256'].lower()
    mapping_rel = Path('Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestAssignedSkillIcons.inl')
    mapping_file = project / mapping_rel
    mapping = {int(n): p for n, p in re.findall(r'case (\d+): return TEXT\("([^"]+)"\);', mapping_file.read_text())}
    repo_mapping = ROOT / 'unreal' / mapping_rel
    prepared_mapping = {int(n): p for n, p in re.findall(r'case (\d+): return TEXT\("([^"]+)"\);', repo_mapping.read_text())}
    assets = {e['number']:project/'Content/UI/Icons/Skills/Assigned'/(e['assetName']+'.uasset') for e in installation['icons']}
    selected = [d for d in decisions if d['category'] == 'selected']
    selected_ids = {d['skillNumber'] for d in selected}
    assert len(selected_ids) == len(selected)
    assert set(mapping) == set(assets), 'Installed mapping and asset sets differ'
    assert set(prepared_mapping) == selected_ids, 'Prepared mapping and selections differ'
    manifest = {e['number']: e for e in installation['icons']}
    source_exports = {e['number']: e for e in read(ROOT / 'unreal/UI/Icons/Skills/assigned-icons.json')['icons']}
    asset_hashes = {Path(e['path']).name: e['sha256'].lower() for e in installation['files']}
    assert set(manifest) == set(mapping), 'Installation evidence and installed mapping differ'
    for nr in mapping:
        assert mapping[nr] == manifest[nr]['assetPath']
        assert sha(assets[nr]) == asset_hashes[assets[nr].name], f'Installed asset changed: {nr}'
    installed_references=installation.get('references',[])
    for entry in installed_references:
        path=project/'Content/UI/Icons/Skills/Assigned'/(entry['assetName']+'.uasset')
        assert path.exists() and sha(path)==asset_hashes[path.name], f'Reference missing or changed: {path}'
    folder_assets=list((project/'Content/UI/Icons/Skills/Assigned').glob('*.uasset'))
    assert len(folder_assets)==len(mapping)+len(installed_references), 'Unregistered assets in the authoritative folder'
    installed_selected = set()
    assert set(source_exports) == selected_ids
    for d in selected:
        nr = d['skillNumber']
        r = records[d['reviewNumber']]
        assert r['sha256'].lower() == source_exports[nr]['sha256'].lower()
        assert prepared_mapping[nr] == source_exports[nr]['assetPath']
        if nr in manifest and manifest[nr]['sha256'].lower() == r['sha256'].lower() and mapping[nr] == source_exports[nr]['assetPath']:
            installed_selected.add(nr)
    pending_installation = sorted(selected_ids - installed_selected)
    corrections_path = IMAGES / 'image-availability-corrections.json'
    corrections = read(corrections_path) if corrections_path.exists() else {}
    user_existing = {s['number'] for s in corrections.get('confirmedExistingByUser', [])}
    user_possible = {s['number'] for s in corrections.get('possiblyExistingByUser', [])}
    index = []
    for s in sorted(catalog, key=lambda x: x['nr']):
        nr = s['nr']
        assigned = [d for d in decisions if d.get('skillNumber') == nr]
        def link(d):
            r = records[d['reviewNumber']]
            return dict(reviewNumber=d['reviewNumber'], path=(Path('SkillImages') / r.get('folder', 'Unzugeordnet') / r['file']).as_posix(), reason=d['reason'])
        chosen = [d for d in assigned if d['category'] == 'selected']
        drafts = [d for d in assigned if d['category'] in ('provisional', 'rework', 'alternative')]
        index.append(dict(nr=nr, name=s['skillName_de'], type=s['type'], classes=s.get('charClass', []),
                          status='selected' if chosen else 'rework-reference' if drafts else 'missing',
                          selectedImage=link(chosen[0]) if chosen else None, draftImages=[link(d) for d in drafts],
                          uncertainCandidateNumbers=[d['reviewNumber'] for d in decisions if nr in d.get('candidateSkillNumbers', [])],
                          legacyDrafts=registry['skills'][str(nr)]['legacyImages']))
        index[-1]['availabilityReview'] = ('selected' if chosen else 'existing-confirmed-by-user' if nr in user_existing
                                           else 'legacy-assignment-present' if index[-1]['legacyDrafts']
                                           else 'possibly-existing-by-user' if nr in user_possible else 'unresolved')
        index[-1]['installationStatus'] = 'installed' if nr in installed_selected else 'pending' if chosen else 'no-current-selection'
    groups = [('Passive', ['passive']), ('Aktive inklusive Heals und Bewegung', ['skill', 'movement']), ('Buffs', ['buff']), ('Selbstbuffs', ['selfBuff'])]
    counts = []
    for label, types in groups:
        subset = [s for s in index if s['type'] in types]
        covered = sum(s['selectedImage'] is not None for s in subset)
        counts.append(dict(category=label, total=len(subset), selected=covered, missing=len(subset)-covered))
    summary = dict(totalSkills=len(index), selectedSkills=len(selected_ids), missingSelectedImage=len(index)-len(selected_ids),
                   coveragePercent=round(100*len(selected_ids)/len(index), 2), skillsWithOnlyReworkReferences=sum(s['status']=='rework-reference' for s in index),
                   imageCounts=dict(Counter(d['category'] for d in decisions)), unrealMappedSkills=len(installed_selected), gameImported=not pending_installation,
                   pendingInstallation=pending_installation,
                   legacyDraftSkillCount=sum(bool(s['legacyDrafts']) for s in index), categories=counts)
    stamp = datetime.now(timezone.utc).isoformat()
    inspection = 'Installed asset files, SHA256 and runtime C++ mapping verified. Native test evidence is recorded separately in unreal-installation.json; no live editor rendering in this audit.'
    write(IMAGES / 'skill-image-index.json', dict(scope='Generated from SkillImages/registry.json; not an independent source.', checkedAt=stamp, inspection=inspection, summary=summary, skills=index))
    tracked = {(IMAGES / r.get('folder', 'Unzugeordnet') / r['file']).resolve() for r in records.values()}
    extra = [p.relative_to(ROOT).as_posix() for p in sorted(IMAGES.rglob('*.png')) if p.resolve() not in tracked]
    reviewed_hashes = {r['sha256'].lower() for r in inventory}
    source_only = [p for p in extra if sha(ROOT / p) not in reviewed_hashes]
    write(IMAGES / 'unreal-image-audit.json', dict(checkedAt=stamp, projectRoot=str(project), mappingFile=str(mapping_file), mappedIcons=len(mapping),
          existingMappedAssets=len(assets), pendingInstallation=pending_installation, inspection=inspection, selectedSourceHashesMatch=True, installedAssetHashesMatch=True,
          nativeValidation=installation['nativeValidation'], nativeValidationScope='Existing installation evidence; not rerun in this audit',
          categories=counts, pngFilesOutsideReviewedPool=extra, duplicatesOfInventory=len(extra)-len(source_only),
          sourceSheetsAndOverviewWithoutIndividualDecision=source_only,
          assets=[dict(nr=n, path=str(p), sha256=sha(p)) for n,p in sorted(assets.items())]))
    reports = IMAGES / 'Listen'
    intro = ['SKILLBILD ABDECKUNG', '', f'Prüfung: {stamp}', f'Gesamter Katalog: {len(index)} eindeutige Skillnummern, klassenübergreifend nur einmal gezählt.',
             f'Fest ausgewählt: {len(selected_ids)}; davon installiert/dateiseitig geprüft: {len(installed_selected)}; Installation offen: {len(pending_installation)}. Ohne Zuordnung im neuen Bildindex: {len(index)-len(selected_ids)}.',
             'Dateiprüfung ohne Sichtprüfung. Separater nativer Prüfnachweis: '+installation.get('nativeTestLog', 'unreal-installation.json')+'; Installationsnachweise und Asset-Hashes stimmen überein.',
             'Aktive enthalten Heals und alle 3 Bewegungsskills. Keine Überschneidung mit Buffs/Selbstbuffs.', '', 'KATEGORIE | GESAMT | AUSGEWÄHLT | AUSWAHL UNGEKLÄRT']
    intro += [f'{c["category"]} | {c["total"]} | {c["selected"]} | {c["missing"]}' for c in counts]
    intro += ['', 'Auswahl ungeklärt bedeutet NICHT sicher fehlende Bilddateien. Verbindliche Übersicht: SkillImages/status.html.',
              'Vorhandene ältere Zuordnungen und vom Nutzer bestätigte Bilder sind in der Prüfliste ausdrücklich gekennzeichnet.']
    intro += ['', 'BILDPOOL (Bildzahlen, keine zusätzlichen abgedeckten Skills):', str(summary['imageCounts']),
              f'{summary["skillsWithOnlyReworkReferences"]} Skills ohne Auswahl haben benannte Vorlagen/vorläufige Zuordnungen; weitere Kandidaten sind nicht freigegeben.',
              f'{summary["imageCounts"].get("alternative",0)} Alternativen werden zusätzlich erhalten; sie erhöhen nicht die Zahl belegter Skills.',
              f'{len(extra)} weitere PNG-Dateien außerhalb des bewerteten Pools: {len(extra)-len(source_only)} identische Inventarkopien, {len(source_only)} Quellen/Sammelbilder/Übersicht ohne eigene Einzelbildentscheidung (im JSON aufgeführt). Nicht als Freigaben gezählt.']
    (reports / 'abdeckung.txt').write_text('\n'.join(intro)+'\n', encoding='utf-8')
    missing = intro[:8] + ['', 'PRÜFLISTE: AUSWAHL IM NEUEN BILDINDEX NICHT VOLLSTÄNDIG AUFGELÖST',
                            'Kein Nachweis fehlender Bilddateien. Ältere Zuordnungen und Nutzerbestätigungen beachten.']
    for label, types in groups:
        subset = [s for s in index if s['type'] in types and not s['selectedImage']]
        missing += ['', f'{label.upper()}: {len(subset)}', '']
        for s in subset:
            details = []
            if s['nr'] in user_existing: details.append('Nutzer bestätigt: Bild bereits vorhanden; Quelle/Laufzeitzuordnung abgleichen')
            elif s['nr'] in user_possible: details.append('Nutzer vermutet vorhandenes Bild; Abgleich offen')
            if s['draftImages']: details.append('Vorlagen/vorläufig: '+', '.join(str(d['reviewNumber']) for d in s['draftImages']))
            if s['uncertainCandidateNumbers']: details.append('ungeklärte Kandidaten: '+', '.join(map(str, s['uncertainCandidateNumbers'])))
            if s['legacyDrafts']: details.append('ältere SpellSet-Zuordnung vorhanden: '+', '.join(s['legacyDrafts']))
            missing.append(f'{s["nr"]:03d} | {s["name"]} | {s["type"]} | '+('; '.join(details) or 'kein zugeordneter Bildentwurf'))
    (reports / 'fehlende-skillbilder.txt').write_text('\n'.join(missing)+'\n', encoding='utf-8')
    assigned = intro[:7] + ['', 'Skillnr | Skill | Bildnr | Datei']
    assigned += [f'{s["nr"]:03d} | {s["name"]} | {s["selectedImage"]["reviewNumber"]:03d} | {s["selectedImage"]["path"]}' for s in index if s['selectedImage']]
    (reports / 'zugeordnete-skills.txt').write_text('\n'.join(assigned)+'\n', encoding='utf-8')
    names = {s['nr']: s['skillName_de'] for s in catalog}
    pending = ['OFFENE BILDER UND VORLAGEN', '', f'Prüfung: {stamp}', 'Bildzahlen und Skillzahlen getrennt; keine neue Freigabe abgeleitet.']
    for category, label in [('provisional','VORLÄUFIG ZUGEORDNET'), ('rework','STILPRÜFUNG/ÜBERARBEITUNG'), ('alternative','ALTERNATIVEN'), ('unassigned','ZUORDNUNG OFFEN')]:
        subset = [d for d in decisions if d['category']==category]
        pending += ['', f'{label}: {len(subset)} Bilder', '']
        for d in subset:
            ids = [d['skillNumber']] if d.get('skillNumber') else d.get('candidateSkillNumbers', [])
            pending += [f'{d["reviewNumber"]:03d} | '+(' / '.join(f'{n:03d} {names[n]}' for n in ids) or 'kein Spieler-Skill festgelegt'), '    '+d['reason']]
    (reports / 'offene-bilder-und-vorlagen.txt').write_text('\n'.join(pending)+'\n', encoding='utf-8')
    # The user's authoritative coverage is the actual Assigned folder and runtime
    # mapping, not the number of source selections elsewhere in the repository.
    live_lines = ['SKILLBILDER IM UNREAL-SPIELPROJEKT', '',
                  f'Prüfung: {stamp}', f'Projekt: {project}',
                  'Verbindlicher Ordner: /Game/UI/Icons/Skills/Assigned',
                  f'Katalog: {len(catalog)} unterschiedliche Skills.',
                  f'Asset-Dateien insgesamt im Ordner: {len(folder_assets)}.',
                  f'Davon ausgewählte Bilder mit eindeutiger Skillzuordnung: {len(mapping)}.',
                  f'Davon zusätzliche Alternativen/Vorlagen/ungeklärte Bilder: {len(installed_references)}.',
                  f'Ohne eigenes Bild in diesem Ordner: {len(catalog)-len(mapping)}.',
                  'Quelldateien, Alternativen und ältere Entwürfe außerhalb dieses Ordners erhöhen diese Zahl nicht.',
                  'Nicht im Ordner bedeutet: Zuordnung/Import oder Bild noch zu erledigen; kein automatischer Auftrag zur Neuerstellung.',
                  '', 'KATEGORIE | SKILLS | IM ASSIGNED-ORDNER | NICHT IM ASSIGNED-ORDNER']
    for label, types in groups:
        subset=[s for s in catalog if s['type'] in types]
        installed=sum(s['nr'] in mapping for s in subset)
        live_lines.append(f'{label} | {len(subset)} | {installed} | {len(subset)-installed}')
    for label, types in groups:
        missing=[s for s in catalog if s['type'] in types and s['nr'] not in mapping]
        live_lines += ['', f'{label.upper()} – NICHT IM ASSIGNED-ORDNER: {len(missing)}', '']
        for s in missing:
            note='keine Klassenzuordnung' if not s.get('charClass') else 'Klasse zugeordnet'
            if s['nr'] in pending_installation: note+='; Bild bereits ausgewählt, Import offen'
            live_lines.append(f'{s["nr"]:03d} | {s["skillName_de"]} | {note}')
    live_lines += ['', 'VOLLSTÄNDIGER INSTALLIERTER BESTAND', 'ASSET | SKILL']
    names={s['nr']:s['skillName_de'] for s in catalog}
    for nr in sorted(mapping):
        note=' | später überarbeiten' if registry['skills'][str(nr)].get('needsVisualUpdate') else ''
        live_lines.append(f'{manifest[nr]["assetName"]} | {names[nr]}{note}')
    live_lines += ['', 'WEITERE BEHALTENE BILDER IM SELBEN ORDNER – KEINE ZUSÄTZLICHE SKILLABDECKUNG']
    for entry in installed_references:
        live_lines.append(f'{entry["assetName"]} | {entry.get("category","reference")} | '+(names.get(entry['number'],'Zuordnung offen')))
    (reports/'skillbilder.txt').write_text('\n'.join(live_lines)+'\n',encoding='utf-8')
    for old in ['abdeckung.txt','fehlende-skillbilder.txt','zugeordnete-skills.txt','offene-bilder-und-vorlagen.txt']:
        (reports/old).write_text('Diese frühere Teilliste wurde ersetzt.\n\nEinzige Bestandsliste: SkillImages/Listen/skillbilder.txt\nMaßgeblich: der tatsächliche Unreal-Ordner /Game/UI/Icons/Skills/Assigned.\nQuell- und Entscheidungsdetails bleiben intern im Register erhalten.\n',encoding='utf-8')
    print(json.dumps(summary, ensure_ascii=False, indent=2))
    print(f'PNG outside reviewed pool: {len(extra)}')


if __name__ == '__main__':
    main()
