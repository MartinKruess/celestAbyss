"""Apply the user's first visual review batch without deleting source images."""
import copy
from pathlib import Path
import skillImageRegistry as m

batch='2026-11-01-first-visual-review'
v=m.read(m.REGISTRY)
if batch in v.get('reviewBatches',[]):
    raise SystemExit('This visual review batch has already been applied.')
before_hashes={r['sha256'].lower() for r in v['reviewedInventory']['images'] if r['status']!='deleted'}
records={r['reviewNumber']:r for r in v['reviewedInventory']['images']}
decisions={d['reviewNumber']:d for d in v['reviewedDecisions']}
reserve=v.setdefault('reserveImages',{})
reason='Nutzer-Sichtprüfung: aus dieser Skillzuordnung herausgenommen, als Reserve für spätere Verwendung behalten.'

def reserve_review(number):
    d=decisions[number];r=records[number]
    old=d.get('skillNumber')
    if d['category']=='selected' and old is not None:
        v['skills'][str(old)]['selectedImageId']=None
    d.update(category='reserve',skillNumber=None,candidateSkillNumbers=[],reason=reason)
    r.update(status='unassigned',classification='reserve',reviewDecision='reserve',skillNumber=None,candidateSkillNumbers=[],assignmentReason=reason)
    reserve[r['sha256'].lower()]=reason

def detach_candidate(review,skill):
    d=decisions[review]
    d['candidateSkillNumbers']=[n for n in d.get('candidateSkillNumbers',[]) if n!=skill]
    records[review]['candidateSkillNumbers']=d['candidateSkillNumbers']
    if not d['candidateSkillNumbers'] and d.get('skillNumber') is None:reserve_review(review)

def detach_legacy(skill):
    s=v['skills'][str(skill)]
    for source in s['legacyImages']:
        key=m.digest(m.ROOT/source)
        reserve[key]=reason
        v['images'][key]['legacyReserve']=True
    s['legacyImages']=[]

def choose(skill,review,text):
    r=records[review]
    m.select_image(v,skill,m.IMAGES/r.get('folder','Unzugeordnet')/r['file'],text)
    v['skills'][str(skill)]['needsVisualUpdate']=False
    # select_image may reuse or append records; refresh our lookup afterwards.
    records.update({r['reviewNumber']:r for r in v['reviewedInventory']['images']})
    decisions.update({d['reviewNumber']:d for d in v['reviewedDecisions']})

for skill in [1,7,16,18,22,26,31,38,39,45,49,69,93]:detach_legacy(skill)
detach_candidate(36,11)
for review in [64,70]:reserve_review(review)
for review in [11,57,63]:detach_candidate(review,14)
reserve_review(35) # Eislanze alternative retained for another use.
reserve_review(62) # Electric field impact variant.
reserve_review(4)  # Clover/coin retained for later use.
reserve_review(50) # Ground lightning impact retained for later use.
reserve_review(76) # Extra dagger attack retained for a later skill.
detach_candidate(36,39)
detach_candidate(118,93)
reserve_review(69)
v['images'][records[69]['sha256'].lower()]['excludedFromUnreal']=True
v['images'][records[69]['sha256'].lower()]['exclusionReason']='Nutzer verlangt Kandidat 069 vollständig aus Unreal; Original bleibt entsprechend abschließender Vorgabe erhalten.'
detach_candidate(75,46)
detach_candidate(75,68)
decisions[75]['candidateSkillNumbers']=sorted(set(decisions[75].get('candidateSkillNumbers',[])+[240]))
records[75]['candidateSkillNumbers']=decisions[75]['candidateSkillNumbers']
decisions[75]['reason']='Nutzer schlägt das Eiskreuz für Permafrost 240 vor; noch keine endgültige Auswahl. Aus Ewiges Eis und kristallisierter Wassersphäre entfernt.'

choose(21,57,'Nutzer wählt Kandidat 057 ausdrücklich für Dash 021.')
choose(87,33,'Nutzer wählt Kandidat 033 für Rotier Schlag 087.')
choose(49,88,'Vom Nutzer delegierter Stilentscheid: Bild 088 zeigt eine klar lesbare zusammenhängende Feuerkugel, weniger zerklüftet als 048. Keine Figur erforderlich.')
reserve_review(48)
choose(38,102,'Vom Nutzer ausdrücklich bestätigter Tausch: bisherige Erdbeben-Alternative 102 wird die Auswahl für Erdbeben 038.')
reserve_review(106)
reserve_review(9)
choose(39,106,'Vom Nutzer ausdrücklich bestätigter Tausch: bisheriges Erdbeben-Bild 106 wird Erdbrecher 039; Beben 015 bleibt separat zu prüfen.')
v.setdefault('reviewBatches',[]).append(batch)
v.setdefault('pendingReviewNotes',[]).extend([
    'Beben 015 vorerst unverändert; aktuelles Bild 175 und gespeicherter Waffen-Bodenschlag wurden gemeinsam gezeigt. Bild 009 bleibt Reserve.',
    'Energieausbruch 034 und Schutz Aura 082 / Kandidat 051 später besprechen; keine neue Zuordnung.',
    'Naturgewalt 081 unverändert; Nutzer möchte dazu später Stellung nehmen.',
    'Permafrost 240 / Eiskreuz 075 nur Vorschlag, nicht endgültig ausgewählt.',
    'Elektrisches Feld 031 behält Bild 124: lesbare räumliche Kuppel, weniger überzeichnet als alte Version. Kugelblitz 069 behält 026.',
    'Schattendolch: zusätzliche Variante 076 in Reserve, fest ausgewähltes Bild 112 erhalten.'
])
m.validate(v)
assert before_hashes <= {r['sha256'].lower() for r in v['reviewedInventory']['images'] if r['status']!='deleted'}
m.write(m.REGISTRY,v)
print('Applied review; all retained image source contents preserved. Candidate 069 excluded from Unreal only.')
