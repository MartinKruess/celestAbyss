"""Inventory all data versions and references, without deleting or changing data."""
import collections,hashlib,json,os,re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
excluded={'node_modules','.git','tmp','outputs','.vs','Intermediate','Saved','Binaries','__pycache__'}
code={};data={};parse_errors=[]
for current,dirs,names in os.walk(root):
    dirs[:]=[d for d in dirs if d not in excluded]
    for name in names:
        p=Path(current)/name
        if p.suffix.lower() not in {'.js','.mjs','.py','.ps1','.cpp','.h','.md'}:continue
        try:code[p.relative_to(root).as_posix()]=p.read_text(encoding='utf-8-sig')
        except UnicodeError:pass
for p in (root/'data').rglob('*'):
    if not p.is_file():continue
    name=p.relative_to(root).as_posix();raw=p.read_bytes()
    item={'path':name,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'scope':'history' if '/history/' in name else 'simulationInput' if '/simulation-inputs/' in name else 'source' if name.startswith('data/source/') else 'working'}
    if p.suffix=='.json':
        try:item['value']=json.loads(raw)
        except Exception as e:parse_errors.append(name)
    data[name]=item

incoming=collections.defaultdict(list)
for target,item in data.items():
    if 'value' not in item:continue
    for source,text in code.items():
        # Both cwd paths and ../data imports contain the project-relative path.
        begin=0;usages=[]
        while True:
            at=text.find(target,begin)
            if at<0:break
            context=text[max(0,at-100):at]
            kind='readerOrDeclaration'
            if re.search(r'(?:writeFile(?:Sync)?|save|write)\s*\([^()]{0,70}$',context):kind='writer'
            if 'audit' in source.lower() or 'retire' in source.lower() or 'cleanup' in source.lower():kind='auditOrCleanup'
            usages.append(kind);begin=at+len(target)
        if usages:incoming[target].append({'source':source,'kinds':sorted(set(usages))})

def pointers(value):
    found=[]
    if isinstance(value,dict):
        for k,v in value.items():
            if isinstance(v,str) and v.startswith('data/') and ('/history/' in v or v.endswith('.json')):found.append((k,v.rstrip('/')))
            found+=pointers(v)
    elif isinstance(value,list):
        for v in value:found+=pointers(v)
    return found

# Resolve dynamic decision.backup + '/file.json' reads conservatively at folder level.
protected_folders={};metadata_users=collections.defaultdict(list)
for path,item in data.items():
    if item['scope'] not in {'working'} or 'value' not in item:continue
    readers=[u['source'] for u in incoming[path] if 'readerOrDeclaration' in u['kinds'] and not u['source'].endswith('.md')]
    for key,target in pointers(item['value']):
        metadata_users[target].append(path)
        if '/history/' in target and readers:
            backup_readers=[s for s in readers if re.search(r'\.'+re.escape(key)+r'\b|\[[\'"]'+re.escape(key)+r'[\'"]\]',code[s])]
            if backup_readers:protected_folders.setdefault(target,[]).extend(backup_readers)

pending_pattern=re.compile(r'(?i)\b(?:pending|notYetDefined|unresolved|notImplemented|toBeDefined|requiresDefinition)\b|noch (?:offen|festzulegen|zu klären|nicht umgesetzt)|später|offen(?:e|en|er)?\b|noch zu (?:besprechen|prüfen)')
def pending(value,path=''):
    out=[]
    if isinstance(value,dict):
        for k,v in value.items():
            q=f'{path}.{k}' if path else k
            if isinstance(v,str) and pending_pattern.search(v):out.append({'field':q,'text':v})
            elif isinstance(v,(dict,list)):out+=pending(v,q)
    elif isinstance(value,list):
        for i,v in enumerate(value):
            if isinstance(v,str) and pending_pattern.search(v):out.append({'field':f'{path}[{i}]','text':v})
            elif isinstance(v,(dict,list)):out+=pending(v,f'{path}[{i}]')
    return out

records=[]
for name,item in data.items():
    value=item.get('value');strong=[u for u in incoming[name] if 'readerOrDeclaration' in u['kinds'] and not u['source'].endswith('.md')]
    dynamic=[(p,users) for p,users in protected_folders.items() if name==p or name.startswith(p+'/')]
    before=bool(re.search(r'(?:^|[-_.])before(?:[-_.]|$)',Path(name).stem))
    is_snapshot=False
    if isinstance(value,list) and value and all(isinstance(v,dict) for v in value):
        is_snapshot=all('nr' in v and ('skillName_de'in v or 'skillName_eng'in v) for v in value) or all('_id' in v for v in value)
    if isinstance(value,dict):
        snapshot_keys={'model','classes','skills','items','database','local','before','after','skill','catalog','classTemplates','sources','generatedAt','timestamp','version','reason','source'}
        is_snapshot=bool(set(value)&{'model','classes','skills','items','database','local','before','skill','catalog'}) and set(value)<=snapshot_keys
    possible=(item['scope']=='history' or before) and not strong and not dynamic
    records.append({k:v for k,v in item.items() if k!='value'}|{
        'incoming':incoming[name],'dynamicConsumers':[p for p,_ in dynamic],'metadataConsumers':metadata_users[name],
        'snapshotShape':is_snapshot,'unreferencedVersionCandidate':possible,
        'pendingNotes':pending(value) if possible and value is not None else [],
        'topKeys':list(value)[:20] if isinstance(value,dict) else ['array'] if isinstance(value,list) else []})
report={'status':'readOnlyInventory','files':records,'protectedFolders':protected_folders,'parseErrors':parse_errors,
 'summary':{'files':len(records),'byScope':dict(collections.Counter(r['scope'] for r in records)),
 'unreferencedVersions':sum(r['unreferencedVersionCandidate'] for r in records),
 'snapshotCandidates':sum(r['unreferencedVersionCandidate'] and r['snapshotShape'] for r in records),
 'candidatesWithPendingNotes':sum(r['unreferencedVersionCandidate'] and bool(r['pendingNotes']) for r in records)}}
(root/'tmp/data-version-chain-audit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps(report['summary'],indent=2))
