"""Apply the reviewed version plan with hash guards and a local recovery archive.

No database, game values, calculation kernels, source art or running processes
are changed. Retained historical files are not declared current truth.
"""
import collections, hashlib, json, re, sys, zipfile
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
STATE=ROOT/'tmp/data-version-cleanup-final-plan.json'
REPORT=ROOT/'data/reports/data-version-cleanup-20261029.json'
BACKUP=ROOT/'tmp/data-version-cleanup-recovery-20261029.zip'
def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def save(p,v):p.write_text(json.dumps(v,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def checked(relative):
    p=ROOT/relative
    assert p.resolve().is_relative_to((ROOT/'data').resolve()),relative
    assert not p.is_symlink(),relative
    assert p.is_file(),relative
    return p
def tap_result(p):
    raw=p.read_bytes()
    text=raw.decode('utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8',errors='replace')
    return {'failures':sorted(re.findall(r'^not ok \d+ - (.*?)\r?$',text,re.M)),
            'totals':dict(re.findall(r'^# (tests|pass|fail|cancelled|skipped) (\d+)',text,re.M)),
            'networkPermissionErrors':text.count('EACCES')}

if '--prepare' in sys.argv:
    assert not STATE.exists(),'Already prepared; inspect existing state instead.'
    audit=read(ROOT/'tmp/data-version-chain-audit.json')
    plan=read(ROOT/'tmp/data-version-cleanup-plan.json')
    records={r['path']:r for r in audit['files']}
    selected={r['path']:{**r,'reason':'superseded snapshot; current schema accounted for; uncovered prose preserved'} for r in plan['selected']}
    groups=collections.defaultdict(list)
    for r in records.values():groups[r['sha256']].append(r)
    # A duplicate with an unknown mechanic is removable only while an identical
    # complete representative remains. Never form a chain through another removal.
    for group in groups.values():
        remaining=[r for r in group if r['path'] not in selected]
        if len(remaining)<2:continue
        remaining.sort(key=lambda r:(r['unreferencedVersionCandidate'],r['scope']=='history',r['path']))
        keeper=remaining[0]
        for r in remaining[1:]:
            if not r['unreferencedVersionCandidate']:continue
            selected[r['path']]={k:r[k] for k in ['path','bytes','sha256','scope']}|{
                'replacement':keeper['path'],'reason':'byte-identical duplicate; complete representative retained','preservedNoteKeys':[]}
    # Extra reference guard for readers constructing a unique filename with join().
    # Existing exact references were classified by the inventory; write-only backup
    # paths are permitted to disappear because they are not calculation inputs.
    protected=[]
    source_paths={u['source'] for r in records.values() for u in r['incoming']}
    source_paths.update(p.relative_to(ROOT).as_posix() for folder in ['tests','services','scripts'] for p in (ROOT/folder).rglob('*') if p.suffix in {'.js','.mjs','.py','.ps1'})
    sources={p:(ROOT/p).read_text(encoding='utf-8-sig',errors='replace') for p in source_paths if not any(t in p.lower() for t in ['audit','cleanup','retire']) and not p.endswith('.md')}
    names=collections.Counter(Path(p).name for p in records)
    for relative in list(selected):
        name=Path(relative).name
        if names[name]!=1:continue
        for source,text in sources.items():
            if relative in text or name not in text:continue
            if re.search(r'readFile|read_text|read_bytes|require\s*\(',text):
                protected.append({'path':relative,'reason':'additional constructed-path reader guard','source':source})
                del selected[relative];break
    # Every successor must survive this operation.
    for r in selected.values():assert r['replacement'] not in selected,r
    retained=[r for p,r in records.items() if p not in selected]
    for r in records.values():assert digest(checked(r['path']))==r['sha256'],'Concurrent change: '+r['path']
    assert not BACKUP.exists(),'Do not overwrite recovery archive.'
    with zipfile.ZipFile(BACKUP,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=3) as archive:
        for r in selected.values():archive.write(checked(r['path']),r['path'])
        for path in ['docs/balancing/index.md','docs/balancing/open-class-balance-points.md']:
            archive.write(ROOT/path,path)
        archive.writestr('cleanup-plan.json',json.dumps(list(selected.values()),ensure_ascii=False))
    with zipfile.ZipFile(BACKUP) as archive:
        assert archive.testzip() is None
        for r in selected.values():assert hashlib.sha256(archive.read(r['path'])).hexdigest()==r['sha256']
    retained_reasons={r['path']:r for r in plan['retained']}
    retained_reasons.update({r['path']:r for r in protected})
    state={'status':'preparedNoDeletion','beforeFiles':len(records),'remove':list(selected.values()),
           'retainedHashes':{r['path']:r['sha256'] for r in retained},
           'retainedReview':[retained_reasons.get(r['path'],{'path':r['path'],'reason':'retained duplicate representative or protected reference'}) for r in retained],
           'protectedDynamicFolders':audit['protectedFolders'],
           'preservedHistoricalContext':{k:v for k,v in plan['preservedNotes'].items() if any(loc['path'] in selected for loc in v['sourceLocations'])},
           'markdownReview':read(ROOT/'tmp/data-cleanup-document-review.json'),
           'baselineTests':tap_result(ROOT/'tmp/data-cleanup-tests-before.tap'),
           'backup':BACKUP.relative_to(ROOT).as_posix(),'backupSha256':digest(BACKUP)}
    save(STATE,state)
    print(json.dumps({'prepared':len(selected),'scopes':dict(collections.Counter(r['scope'] for r in selected.values())),
                      'bytes':sum(r['bytes'] for r in selected.values()),'recoveryBytes':BACKUP.stat().st_size,
                      'retained':len(retained),'preservedContexts':len(state['preservedHistoricalContext']),'extraReferenceGuards':protected},indent=2))
elif '--apply' in sys.argv:
    state=read(STATE)
    assert state['status']=='preparedNoDeletion'
    assert not REPORT.exists(),'Do not replace an applied report.'
    assert digest(BACKUP)==state['backupSha256']
    for relative,expected in state['retainedHashes'].items():assert digest(checked(relative))==expected,'Concurrent retained change: '+relative
    for r in state['remove']:assert digest(checked(r['path']))==r['sha256'],'Concurrent removal change: '+r['path']
    # All absolute targets are verified before the first unlink. Remove only these
    # files and afterwards only empty directories, never recursively delete.
    for r in state['remove']:checked(r['path']).unlink()
    parents=set()
    for r in state['remove']:
        p=(ROOT/r['path']).parent
        while p!=(ROOT/'data') and p.is_relative_to(ROOT/'data'):
            parents.add(p);p=p.parent
    removed_dirs=0
    for p in sorted(parents,key=lambda p:len(p.parts),reverse=True):
        if p.exists() and not any(p.iterdir()):p.rmdir();removed_dirs+=1
    for relative,expected in state['retainedHashes'].items():assert digest(checked(relative))==expected
    report={**state,'status':'applied','date':'2026-10-29','removedEmptyDirectories':removed_dirs,
            'scope':'All data files inventoried; superseded and identical unreferenced versions removed conservatively. Markdown retained where no complete successor was demonstrated.',
            'historicalContextPolicy':'Unverified historical context, potentially already resolved. Not current requirements, numerical truth or instructions to reimplement abandoned features.',
            'gameValuesChanged':False,'databaseWritten':False,'processesRestarted':False,
            'summary':{'removed':len(state['remove']),'byScope':dict(collections.Counter(r['scope'] for r in state['remove'])),
                       'removedDataBytes':sum(r['bytes'] for r in state['remove']),
                       'remainingDataFiles':len(list((ROOT/'data').rglob('*'))),'preservedContexts':len(state['preservedHistoricalContext'])}}
    report['summary']['remainingDataFiles']=sum(p.is_file() for p in (ROOT/'data').rglob('*'))+1
    save(REPORT,report)
    state['status']='applied';save(STATE,state)
    print(json.dumps(report['summary'],indent=2))
elif '--verify' in sys.argv:
    report=read(REPORT)
    after=tap_result(ROOT/'tmp/data-cleanup-tests-after.tap')
    before=report['baselineTests']
    assert after['totals']==before['totals'],(before['totals'],after['totals'])
    assert after['failures']==before['failures'],'Test failure set changed'
    for relative,expected in report['retainedHashes'].items():assert digest(checked(relative))==expected,relative
    assert all(not (ROOT/r['path']).exists() for r in report['remove'])
    report['verification']={'retainedDataHashesUnchanged':len(report['retainedHashes']),
                            'afterTests':after,'newTestFailures':0,'removedPathsAbsent':True}
    save(REPORT,report)
    print(json.dumps({'newTestFailures':0,'tests':after['totals'],'retainedHashes':len(report['retainedHashes'])},indent=2))
else:print('Use --prepare, --apply, or --verify.')
