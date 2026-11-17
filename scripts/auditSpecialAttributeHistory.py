"""Read-only inventory of Faith/Victim/Ambush remnants and their consumers.

Mentions are evidence to review, never automatic deletion instructions.
"""
import collections,hashlib,json,re
from pathlib import Path

root=Path(__file__).resolve().parents[1]
terms={'faith','victim','vic','ambush','amb'}
words=re.compile(r'(?i)\b(?:faith|victim|ambush)\b')
path_pattern=re.compile(r'(?:data|docs|scripts|services|tests)/[A-Za-z0-9_./:%+-]+\.(?:json|md|js|py)')
records={};sources={};incoming=collections.defaultdict(list)
for directory in ['data','docs','scripts','services','tests','models','unreal/Plugins/CelestFrontendApi/Source']:
    for file in (root/directory).rglob('*'):
        if not file.is_file() or file.suffix.lower() not in {'.json','.md','.js','.py','.cpp','.h'}:continue
        relative=file.relative_to(root).as_posix()
        try:text=file.read_text(encoding='utf-8-sig')
        except UnicodeError:continue
        sources[relative]=text
        for match in set(path_pattern.findall(text)):
            if (root/match).is_file():incoming[match].append(relative)

def inspect(value,path='',found=None):
    if found is None:found=[]
    if isinstance(value,dict):
        for key,child in value.items():
            current=f'{path}.{key}' if path else key
            if key.lower() in terms and child not in (0,None,False,'',[],{}):
                found.append(dict(path=current,value=child if not isinstance(child,(dict,list)) else 'structured definition'))
            if key in {'attribute','sourceStat','targetStat','bonusStat','stat','key'} and isinstance(child,str) and child.lower() in terms:
                found.append(dict(path=current,value=child))
            inspect(child,current,found)
    elif isinstance(value,list):
        for index,child in enumerate(value):inspect(child,f'{path}[{index}]',found)
    return found

for path,text in sources.items():
    if not path.startswith('data/') or not path.endswith('.json'):continue
    try:data=json.loads(text)
    except json.JSONDecodeError:continue
    findings=inspect(data)
    named=bool(words.search(Path(path).stem)) or any(t in Path(path).stem for t in ['special-attribute','single-intelligence','caster-conversion'])
    if not findings and not named:continue
    records[path]=dict(path=path,scope='history' if '/history/' in path else 'frozenSimulationInput' if '/simulation-inputs/' in path else 'currentTree',
        bytes=len(text.encode('utf-8')),sha256=hashlib.sha256((root/path).read_bytes()).hexdigest(),
        strongFieldCount=len(findings),examples=findings[:8],
        generatedAt=data.get('generatedAt',data.get('exportedAt')) if isinstance(data,dict) else None,
        topKeys=list(data)[:14] if isinstance(data,dict) else ['array'],
        references=sorted(set(incoming[path])))

result=dict(scope='Read-only semantic-field scan. Zero compatibility fields and prose mentions alone are not classified as active formulas.',
    summary=dict(dataJsonFiles=sum(p.startswith('data/') and p.endswith('.json') for p in sources),
        matchingFiles=len(records),byScope=dict(collections.Counter(r['scope'] for r in records.values()))),files=list(records.values()))
(root/'tmp/special-attribute-history-scan.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps(result['summary'],indent=2))
for record in records.values():
    if record['scope']=='currentTree' and (record['strongFieldCount'] or any(t in Path(record['path']).stem for t in ['special-attribute','single-intelligence','faith','victim','ambush'])):
        print(f"{record['path']} | fields={record['strongFieldCount']} refs={len(record['references'])}")
