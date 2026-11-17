"""Retire the explicitly reviewed Faith/Victim experiments, preserving consumers."""
import argparse,hashlib,json,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('--prepare',action='store_true');parser.add_argument('--apply',action='store_true');args=parser.parse_args()
audit_path=root/'data/reports/special-attribute-history-audit.json'
audit=json.loads(audit_path.read_text(encoding='utf-8'))
state_path=root/'tmp/special-attribute-retirement-plan.json'
if args.prepare:
    assert audit['status']=='auditOnlyNoDeletion'
    paths=[f['path'] for f in audit['focusReviewFiles']]+[
        'data/balancing/single-intelligence-mages-decision.json',
        'data/balancing/single-intelligence-mages-damage-comparison.json',
        'data/balancing/luminet-faith-fortification-decision.json',
    ]
    scripts=[
        'setTwoMageInt16Faith18.js','setTwoMageInt17Special19.js','removeThreeCasterConversionBonuses.js',
        'calculateSpecialAttributeUnlockScenario.js','probeLuminetFaithFortification.js',
        'probeLuminetFaithFortificationThirty.js','probeLuminetFaithFortificationForty.js',
        'addRogueAmbushR6Conversion.js','applySingleIntelligenceMages.js','applyLuminetFaithFortification.js',
    ]
    paths += ['scripts/'+s for s in scripts]
    records=[]
    for path in paths:
        file=root/path;assert file.is_file() and not file.is_symlink() and file.resolve().is_relative_to(root.resolve())
        records.append(dict(path=path,sha256=hashlib.sha256(file.read_bytes()).hexdigest(),bytes=file.stat().st_size))
    protected=['data/skills.json','data/skills.manifest.json','data/class-templates.json','data/balancing/attribute-model.json',
               'data/balancing/class-comparison-level60.json','data/balancing/all-class-timed-damage.json']
    unchanged={p:hashlib.sha256((root/p).read_bytes()).hexdigest() for p in protected}
    comparison=json.loads((root/'data/balancing/single-intelligence-mages-damage-comparison.json').read_text(encoding='utf-8-sig'))
    source=next(c for c in comparison['classes'] if c['key']=='ritualist')
    entry=dict(key='ritualist',skillsPreferred=dict(search=source['skillsPreferred']['search'],result=dict(config=source['skillsPreferred']['result']['config'])))
    seed=dict(purpose='Attack search seed only, not a damage result or live stat definition.',classes=[entry])
    destination=root/'data/balancing/caster-search-seeds.json';assert not destination.exists()
    destination.write_text(json.dumps(seed,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    (root/'tmp/special-attribute-original-search-seed.json').write_text(json.dumps(entry)+'\n')
    backup=root/'tmp/special-attribute-retirement-backup.zip';assert not backup.exists()
    with zipfile.ZipFile(backup,'w',compression=zipfile.ZIP_DEFLATED) as archive:
        for record in records:archive.write(root/record['path'],record['path'])
        for path in ['tests/singleIntelligenceMages.test.js','tests/skillProgression.test.js',
                     'scripts/recheckKnownCasterPolicies.js','scripts/simulateFireballEnergyMinusHundred.js',
                     'docs/character-stat-foundation.md','docs/balancing/all-class-timed-damage.md','scripts/calculateAllClassTimedDamage.js']:
            archive.write(root/path,path)
    state_path.write_text(json.dumps(dict(removed=records,protected=unchanged,backup=backup.relative_to(root).as_posix()),indent=2)+'\n')
    print(f'Prepared {len(records)} files; 21 data/report/history files and {len(scripts)} retired one-shot scripts. Search seed extracted unchanged.')
elif args.apply:
    state=json.loads(state_path.read_text());assert audit['status']=='auditOnlyNoDeletion'
    assert all(hashlib.sha256((root/p).read_bytes()).hexdigest()==digest for p,digest in state['protected'].items())
    deleted={r['path'] for r in state['removed']}
    # Audit reports and this explicit cleanup plan are descriptive, not consumers.
    violations=[]
    for folder in ['scripts','services','tests','models','docs']:
        for file in (root/folder).rglob('*'):
            if not file.is_file() or file.suffix not in {'.js','.py','.md'}:continue
            path=file.relative_to(root).as_posix()
            if path in deleted or file==Path(__file__).resolve():continue
            text=file.read_text(encoding='utf-8-sig')
            for old in deleted:
                if old in text or Path(old).name in text and old.startswith('scripts/'):
                    violations.append((path,old))
    assert not violations,violations
    with zipfile.ZipFile(root/state['backup']) as archive:
        assert archive.testzip() is None
        for record in state['removed']:
            file=root/record['path'];assert file.resolve().is_relative_to(root.resolve()) and not file.is_symlink()
            assert hashlib.sha256(file.read_bytes()).hexdigest()==record['sha256']
            assert hashlib.sha256(archive.read(record['path'])).hexdigest()==record['sha256']
    for record in state['removed']:(root/record['path']).unlink()
    # Remove only empty reviewed backup directories, never recursive trees.
    for parent in sorted({(root/r['path']).parent for r in state['removed']},key=lambda p:len(p.parts),reverse=True):
        if parent.is_relative_to(root/'data/balancing/history') and parent!=root/'data/balancing/history' and not any(parent.iterdir()):parent.rmdir()
    audit['status']='reviewedCleanupApplied'
    audit['changes']=dict(filesDeleted=len(state['removed']),dataFilesDeleted=sum(r['path'].startswith('data/') for r in state['removed']),
        retiredScriptsDeleted=sum(r['path'].startswith('scripts/') for r in state['removed']),
        bytesRemoved=sum(r['bytes'] for r in state['removed']),removed=state['removed'],
        extractedSearchSeed='data/balancing/caster-search-seeds.json',searchSeedPreservedExactly=True,
        protectedHashesUnchanged=state['protected'],temporaryRecoveryBackup=state['backup'],gameValuesChanged=False,databaseWritten=False)
    for entry in audit['focusReviewFiles']:entry['classification']='removedAfterConsumerReview'
    audit_path.write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in audit['changes'].items() if k in ['filesDeleted','dataFilesDeleted','retiredScriptsDeleted','bytesRemoved','gameValuesChanged']},indent=2))
else:
    print('Use --prepare to extract dependencies and save the reviewed plan, then --apply after consumer verification.')
