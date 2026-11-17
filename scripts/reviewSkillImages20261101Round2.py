"""Apply the user's second visual review batch without deleting source images."""
import copy
from pathlib import Path
import skillImageRegistry as m

batch='2026-11-01-second-visual-review'
v=m.read(m.REGISTRY)
if batch in v.get('reviewBatches',[]):
    raise SystemExit('This visual review batch has already been applied.')
before_hashes={r['sha256'].lower() for r in v['reviewedInventory']['images'] if r['status']!='deleted'}
records={r['reviewNumber']:r for r in v['reviewedInventory']['images']}
decisions={d['reviewNumber']:d for d in v['reviewedDecisions']}
reserve=v.setdefault('reserveImages',{})
reason='Nutzer-SichtprÃ¼fung: aus dieser Skillzuordnung herausgenommen, als Reserve fÃ¼r spÃ¤tere Verwendung behalten.'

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


def detach_all(skill):
    # Remove only this skill's nonselected links; retain other skill uses.
    for d in list(v['reviewedDecisions']):
        if d.get('skillNumber')==skill and d['category']!='selected':reserve_review(d['reviewNumber'])
        elif skill in d.get('candidateSkillNumbers',[]):detach_candidate(d['reviewNumber'],skill)
    detach_legacy(skill)

for skill in [103,104]:detach_candidate(80,skill)
choose(107,167,'Nutzer akzeptiert das Bild von Strahlende Rüstung vorläufig auch für Stählerne Rüstung; ausdrücklich unter Vorbehalt.')
v['skills']['107']['selectionNote']='Unter Vorbehalt: gemeinsam verwendetes Rüstungsbild später auf Eignung prüfen.'
choose(109,162,'Nutzer wählt das verbliebene Bild für Sturm der Wut trotz noch überfüllter Darstellung.')
v['skills']['109']['selectionNote']='Akzeptiert; Darstellung später gegebenenfalls beruhigen (weniger Gegner und Effekte).'
for skill in [115,124,125,126,128,131,136,138,144,150,171,191,192,201,212,221,224,228,231,235,255,256]:detach_all(skill)
v['skills']['201']['needsVisualUpdate']=True
v['skills']['201']['selectionNote']='Überarbeiten: Schwert und Axt bleiben vorerst; künftig weitere Waffen darstellen. Schwert-und-Schild-Kandidat entfernt.'
# Candidate 131 is explicitly deleted, unlike the detached reusable reserves.
r=records[131];key=r['sha256'].lower()
v['reviewedDecisions']=[d for d in v['reviewedDecisions'] if d['reviewNumber']!=131]
r.update(status='deleted',classification='deleted',reviewDecision='deleted',skillNumber=None,candidateSkillNumbers=[],assignmentReason='Nutzer verlangt vollständige Löschung von Kandidat 131 aus der Projektsammlung und Unreal.')
v['images'][key].update(excludedFromUnreal=True,exclusionReason='Kandidat 131 ausdrücklich gelöscht; private Downloads bleiben unangetastet.')
v.get('reserveImages',{}).pop(key,None)
# Delete only exact, verified copies inside the project's SkillImages tree.
for raw in v['images'][key]['locations']:
    path=Path(raw);path=path if path.is_absolute() else m.ROOT/path
    if path.resolve().is_relative_to(m.IMAGES.resolve()) and path.is_file():
        assert m.digest(path)==key
        path.unlink()
v.setdefault('reviewBatches',[]).append(batch)
v.setdefault('pendingReviewNotes',[]).extend([
 'Seelenernte 105: Skelett/Kandidat 080 wirkt zu hart und cyanbetont und zeigt eher Zerstörung als Seelenernte. Empfehlung: neues Bild; keine automatische Auswahl.',
 'Windfesseln 125: Bild 103 behalten (realistischere Materialien, klar lesbare Fesselwirkung); übrige Varianten in Reserve.',
 'Meteoritenschauer 235: Bild 104 behalten (deutliche Meteorwirkung, weniger grafisch überzeichnet); übrige Varianten in Reserve.',
 'Felsensalve 256: Bild 139 behalten (gezielter Steinbeschuss erkennbar); goldene ältere Salve in Reserve.',
 'Luminus 231 behält Bild 133. Altes Lichtzeichen in Reserve; mögliche spätere Verwendung für Heiliges Kreuz 215, Heilige Vernichtung 216 oder Wiederbelebung nur besprechen, noch keine Zuordnung.',
 'Attentäter 238: Bilder 151 und Kandidat 030 unverändert lassen. Später mit Reflexe und Beweglichkeit vergleichen.',
 'Beben ist Skill 015, ausgewähltes älteres Bild 175; bleibt unverändert und zur Überarbeitung markiert.',
 'Kandidat 131 ausdrücklich aus Projektquellen und Unreal entfernt; Downloads des Nutzers unverändert.'
])
m.validate(v)
assert before_hashes-{key} <= {r['sha256'].lower() for r in v['reviewedInventory']['images'] if r['status']!='deleted'}
m.write(m.REGISTRY,v)
print('Applied second review; only candidate 131 removed from project source images.')
