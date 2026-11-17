"""Remove reviewed redundant presentation files; preserve data and calculations."""
import argparse,hashlib,json,re,zipfile
from datetime import datetime
from pathlib import Path

root=Path(__file__).resolve().parents[1]
replacements={
 'docs/balancing/passive-skills.md':'docs/balancing/all-skills.md',
 'docs/balancing/remaining-passive-skills.md':'docs/balancing/all-skills.md',
 'docs/balancing/group-buffs.md':'docs/balancing/all-skills.md',
 'docs/balancing/all-class-buffed-timed-damage.md':'docs/balancing/all-class-timed-damage.md',
 'docs/balancing/all-class-ten-minute-party-buff-final.md':'docs/balancing/all-class-timed-damage.md',
 'docs/balancing/r6-flower-armor-sets.md':'docs/balancing/r6-armor-sets.md',
}
parser=argparse.ArgumentParser();parser.add_argument('--apply',action='store_true');args=parser.parse_args()
paths=[]
for relative,replacement in replacements.items():
    assert (root/replacement).is_file()
    if (root/relative).is_file():paths.append((root/relative,'Superseded subset or redirect',replacement))
for file in (root/'SkillImages').glob('*.jpg'):
    if re.fullmatch(r'(sichtung-\d+-(?:bilder|mit-zuordnung)-\d+|einzelbilder-bereinigt-\d+)',file.stem):
        paths.append((file,'Superseded numbered contact-sheet copy','SkillImages/einzelbilder-uebersicht-*.jpg'))
for file,_,_ in paths:
    assert file.resolve().is_relative_to(root.resolve()) and not file.is_symlink()
records=[dict(path=str(f.relative_to(root)).replace('\\','/'),reason=reason,replacement=replacement,
              bytes=f.stat().st_size,sha256=hashlib.sha256(f.read_bytes()).hexdigest()) for f,reason,replacement in paths]
print(json.dumps(dict(files=len(records),bytes=sum(r['bytes'] for r in records),markdown=sum(r['path'].endswith('.md') for r in records)),indent=2))
if not args.apply:raise SystemExit()
if (root/'data/reports/documentation-cleanup-20261029.json').exists():
    raise SystemExit('This reviewed cleanup has already been applied; preserve its manifest and backup.')
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
backup=root/'tmp'/f'documentation-cleanup-{stamp}.zip'
with zipfile.ZipFile(backup,'w',compression=zipfile.ZIP_DEFLATED) as archive:
    for file,_,_ in paths:archive.write(file,str(file.relative_to(root)))
    for relative in ['scripts/buildAllSkillsReview.js','scripts/buildGroupBuffReview.js','scripts/buildFiveSlotArmor.js',
                     'scripts/calculateComparableBuffScenarios.js','scripts/calculateTenMinutePartyBuffFinal.js',
                     'scripts/renderSkillImageReview.py','docs/balancing/open-class-balance-points.md','docs/balancing/index.md']:
        archive.write(root/relative,relative)
with zipfile.ZipFile(backup) as archive:
    for record in records:assert hashlib.sha256(archive.read(record['path'])).hexdigest()==record['sha256']
for file,_,_ in paths:file.unlink()
report=dict(date='2026-10-29',scope='Redundant Markdown subsets/redirects and old contact sheets only; no gameplay, database, calculations, source art or skill definitions removed.',
            backup=str(backup.relative_to(root)).replace('\\','/'),removed=records,
            filesRemoved=len(records),bytesRemoved=sum(r['bytes'] for r in records),markdownRemoved=sum(r['path'].endswith('.md') for r in records))
(root/'data/reports/documentation-cleanup-20261029.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
