"""Select superseded version snapshots and preserve uncovered planning context."""
import collections,hashlib,json,re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
audit=json.loads((root/'tmp/data-version-chain-audit.json').read_text(encoding='utf-8'))
records=audit['files'];by_path={r['path']:r for r in records}
catalog=json.loads((root/'data/skills.json').read_text(encoding='utf-8-sig'))
skills={s['nr']:s for s in catalog}
classes={c['key']:c for c in json.loads((root/'data/class-templates.json').read_text(encoding='utf-8-sig'))}
current=collections.defaultdict(list)
for r in records:
    p=r['path']
    if r['scope'] in {'history','simulationInput','source'} or re.search(r'(^|[-_.])before([-_.]|$)',Path(p).stem):continue
    if p.startswith('data/reports/'):continue
    current[Path(p).name].append(p)
def lookup(value):
    if isinstance(value,dict) and 'nr' in value and ('skillName_de' in value or 'skillName_eng'in value):
        return 'data/skills.json' if value['nr'] in skills else None
    if isinstance(value,dict) and value.get('key') in classes and ('statConversions'in value or 'baseStats'in value):return 'data/class-templates.json'
    if isinstance(value,list) and value and all(isinstance(x,dict) and 'nr'in x and ('skillName_de'in x or 'skillName_eng'in x) for x in value):
        return 'data/skills.json' if all(x['nr'] in skills or x['nr'] in {198,199} for x in value) else None
    if isinstance(value,list) and value and all(isinstance(x,dict) and x.get('key') in classes and ('baseStats'in x or 'statConversions'in x) for x in value):return 'data/class-templates.json'
    return None
def replacement(record,value):
    entity=lookup(value)
    if entity:return entity
    name=Path(record['path']).name
    names=[name,name.replace('-before.','.'),name.replace('before-','')]
    matches=set(p for n in names for p in current.get(n,[]) if p!=record['path'])
    if len(matches)==1:return matches.pop()
    if isinstance(value,dict):
        keys=set(value)
        if {'rerunComparison','inputHashes','results','durationSeconds'}<=keys:return 'data/balancing/all-class-timed-damage.json'
        if {'scenarios','baselineTotals','controls'}<=keys:return 'data/balancing/all-class-buff-scenarios.json'
        if {'level','rank','rows','passiveRows'}<=keys:return 'data/balancing/class-comparison-level60.json'
        if keys<={'model','classes','regeneration'} and 'model'in keys:return 'data/balancing/attribute-model.json'
    return None

def note_context(value,field):
    parts=re.findall(r'([^.[\]]+)|\[(\d+)\]',field)
    cursor=value;identity={};parents=[]
    for token,index in parts:
        if isinstance(cursor,dict):
            if 'nr'in cursor:identity={k:cursor[k] for k in ['nr','skillName_de','skillName_eng'] if k in cursor}
            elif 'key'in cursor and ('baseStats'in cursor or 'statConversions'in cursor):identity={'classKey':cursor['key']}
        parents.append(cursor)
        cursor=cursor[int(index)] if index else cursor[token]
    parent=parents[-1] if parents else value
    if not isinstance(parent,dict):parent={'value':cursor}
    # Sibling configuration matters; never truncate it silently.
    if len(json.dumps(parent,ensure_ascii=False))>30000:return None
    return {'entity':identity,'configurationContext':parent}

def schema(value,prefix=''):
    result=set()
    if isinstance(value,dict):
        for key,child in value.items():
            path=prefix+'.'+key if prefix else key
            result.add(path)
            result.update(schema(child,path))
    elif isinstance(value,list):
        for child in value:result.update(schema(child,prefix+'[]'))
    return result

narrative=re.compile(r'(?i)note|rule|assumption|limitation|decision|todo|pending|proposal|planned|unresolved|requirement|openquestion|reason|purpose')
def narrative_notes(value,prefix='',in_narrative=False):
    out=[]
    if isinstance(value,dict):
        for key,child in value.items():
            path=prefix+'.'+key if prefix else key
            active=in_narrative or bool(narrative.search(key))
            if isinstance(child,str) and active:out.append({'field':path,'text':child})
            elif isinstance(child,(dict,list)):out.extend(narrative_notes(child,path,active))
    elif isinstance(value,list):
        for i,child in enumerate(value):
            path=f'{prefix}[{i}]'
            if isinstance(child,str) and in_narrative:out.append({'field':path,'text':child})
            elif isinstance(child,(dict,list)):out.extend(narrative_notes(child,path,in_narrative))
    return out

skill_schemas={nr:schema(s) for nr,s in skills.items()}
target_schemas={}
def missing_fields(value,target,target_path):
    # Compare each skill against its own successor; fields on a different skill
    # cannot prove that an old mechanic was carried forward.
    if lookup(value)=='data/skills.json':
        items=value if isinstance(value,list) else [value]
        missing=set()
        for item in items:
            if item['nr'] not in skills:return {'retired skill requires individual review'}
            missing.update(schema(item)-skill_schemas[item['nr']])
        return missing
    if target_path not in target_schemas:target_schemas[target_path]=schema(target)
    return schema(value)-target_schemas[target_path]

selected=[];keep=[];notes={};texts={};target_values={}
for r in records:
    if not r['unreferencedVersionCandidate'] or not r['path'].endswith('.json'):
        keep.append({'path':r['path'],'reason':'current/source/frozen input, or still referenced'});continue
    file=root/r['path']
    try:value=json.loads(file.read_text(encoding='utf-8-sig'))
    except Exception:
        keep.append({'path':r['path'],'reason':'not a readable JSON snapshot'});continue
    target=replacement(r,value)
    if not target or target not in by_path:
        keep.append({'path':r['path'],'reason':'no unambiguous current successor'});continue
    # Free-standing proposals and decisions are not snapshots simply because they have a successor.
    if r['scope']=='working' and not re.search(r'(^|[-_.])before([-_.]|$)',file.stem):
        keep.append({'path':r['path'],'reason':'working decision/proposal'});continue
    if target not in texts:
        texts[target]=(root/target).read_text(encoding='utf-8-sig')
        target_values[target]=json.loads(texts[target])
    target_text=texts[target]
    target_value=target_values[target]
    if isinstance(value,dict) and isinstance(target_value,dict) and any(k in value and k in target_value and value[k]!=target_value[k] for k in ['level','rank','durationSeconds']):
        keep.append({'path':r['path'],'reason':'different benchmark level/rank/duration'});continue
    extra=missing_fields(value,target_value,target)
    # Preserve unknown schema changes instead of guessing that they were abandoned.
    # Mongo's __v is persistence revision metadata, never a gameplay rule or plan.
    unknown=[field for field in extra if field!='__v' and not any(narrative.search(part) for part in field.split('.'))]
    if unknown:
        keep.append({'path':r['path'],'reason':'successor lacks fields; individual review required','fields':sorted(unknown)});continue
    uncovered=[];safe=True
    all_notes={note['field']:note for note in r['pendingNotes']+narrative_notes(value)}
    for note in all_notes.values():
        if note['text'] in target_text:continue
        context=note_context(value,note['field'])
        if context is None:safe=False;break
        payload={'field':re.sub(r'\[\d+\]','[]',note['field']),'text':note['text'],**context}
        fingerprint=hashlib.sha256(json.dumps(payload,sort_keys=True,ensure_ascii=False).encode()).hexdigest()
        uncovered.append((fingerprint,payload,note['field']))
    if not safe:
        keep.append({'path':r['path'],'reason':'open-planning context too large to extract safely'});continue
    for fingerprint,payload,original_field in uncovered:
        note=notes.setdefault(fingerprint,{**payload,'sourceLocations':[],'status':'historicalUnverifiedMayAlreadyBeResolvedNotAnImplementationInstruction'})
        note['sourceLocations'].append({'path':r['path'],'field':original_field,'successor':target})
    selected.append({'path':r['path'],'sha256':r['sha256'],'bytes':r['bytes'],'scope':r['scope'],
                     'replacement':target,'preservedNoteKeys':[f for f,_,_ in uncovered]})

plan={'status':'proposedNoDeletion','inputInventoryFiles':len(records),'selected':selected,'retained':keep,'preservedNotes':notes,
 'summary':{'selected':len(selected),'byScope':dict(collections.Counter(r['scope'] for r in selected)),
 'bytes':sum(r['bytes'] for r in selected),'uniqueUncoveredNotes':len(notes),'retained':len(keep)}}
(root/'tmp/data-version-cleanup-plan.json').write_text(json.dumps(plan,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps(plan['summary'],indent=2))
