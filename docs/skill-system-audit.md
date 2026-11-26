Aktualisierung: Zielschuss 130, Widerliches Gebräu 168, Energie des Lebens 170, Mana Umwandlung 200 und Lichtblitz 210 wurden auf Nutzerwunsch endgültig aus Datenbank und aktuellem Katalog gelöscht. Aktuell 256 Definitionen, davon 245 zugeordnet und 11 ohne Klassenzuordnung. Frühere Prüfnachweise im Dokument beschreiben den damaligen Stand.

# Bestandsaufnahme Skills und begonnene Spielsysteme

## Dunkler Schleier, Schattenschlag und Schattendolch

188/92/90 sind an Tarnzustand, Betrachtersichtbarkeit, Monster-Erkennung und eigene
Aggro sowie die vorhandenen Treffer-/Bewegungspfade angeschlossen. 0,5 Sekunden
Anlauf nach dem Cast, danach volle 5/8 Sekunden; einzige Angriffs-Ausnahme ist
Schattenschlag. Schattendolch deckt beim Losstürmen auf. Regeln sind in der Datenbank
gespeichert. 55 JS-Tests und 25 native Gruppen prüfen das Paket, einschließlich
realer Schadensfläche. Gruppen-/Begleitersichtbarkeit und visuelle Abnahme bleiben
separat. Maßgeblich ist die aktuelle Restansicht samt Abschlussprotokoll.

## Gute Reflexe und Dash: angeschlossen

Gute Reflexe 183 und Dash 21 sind angeschlossen und im Spielprojekt installiert.
Der ausdrücklich bestätigte Rabatt beträgt 0,20, mit Kostenminimum null;
Dash-Rangwerte bleiben unverändert. 52 gezielte JS-Tests und 24 native Gruppen
prüfen das Paket. Kriegerischer Ansturm hat jetzt die gespeicherten Vorgaben
Schildsturm-Referenz, ein Meter Rückstoß und keine Bossverschiebung, seine Ausführung
bleibt beim späteren Bewegungsdurchgang. Aktueller Stand im Abschlussprotokoll.

## Neuester Abschluss: verbleibende PvE-Anschlüsse

Energieausbruch 34, letzte Kampfphase von Ungebrochen 177, Vergessener Zauber 222
sowie Aggro/Provokation 19/55/94/158/165 sind im vorhandenen PvE-Spielpfad umgesetzt,
installiert und geprüft. 49 gezielte JavaScript-Tests, 23 Backend-Speicher-/HTTP-Tests
und 23 native Gruppen bestanden; native Wiederholung auch im Spielprojekt erfolgreich.
Für alle Skills gelten zunächst identische Werte und Wirkungen in PvE und PvP;
Abweichungen nur nach ausdrücklicher Entscheidung. Aktueller Umfang bleibt PvE.
Die gemeinsamen Regeln und späteren Pakete stehen in der [aktuellen Restansicht](single-target-runtime.md). Ältere Abschnitte sind
historische Bestandsaufnahmen und keine erneute offene Einbauliste.

## Zuletzt installiert: Zustandsfilter, Angriffsreaktionen und Permafrost

167/260, 247, 257, 189 mit 238 und 240 sind angeschlossen. 44 gezielte
JavaScript-Tests und 21 native Testgruppen bestanden, die nativen Gruppen auch
im installierten Spielprojekt. Permafrost hat mindestens 1 Sekunde Cooldown;
Rabatt ausschließlich auf neue Cooldowns. Datenbankabgleich und Hashprüfung
sind erfolgreich. Details und Grenzen im [Abschlussprotokoll](single-target-runtime-completed.md).

## Trefferpassiven: installiert und geprüft – 31. Oktober 2026

Elementarenergie 32, Gefrierbrand 54 und Lähmung 84 sind am serverseitigen Trefferablauf angeschlossen und mit Sicherung im Spielprojekt installiert. 60 gezielte Backendtests und 16 native Testgruppen bestanden; alle 16 Gruppen auch im installierten Spielprojekt. Persönliche Spielabnahme bleibt offen. Elementarenergie zählt eigene Angriffsaktionen und wirkt nach dem Treffer; Lähmung betrifft tatsächlich getroffene Elektroziele, ohne Überspringen; Gefrierbrand addiert die Einfrierchance, gibt den Eisbonus und bindet seine beiden festen DoT-Ticks an das tatsächliche Einfrieren. Bosse erhalten weder Einfrieren/Paralyse noch den daran gebundenen Gefrierbrand-DoT. Installation: tmp/target-passives-installed.json.

Aktuelle verbleibende Arbeit ausschließlich in der [Restansicht](single-target-runtime.md). Die älteren Abschnitte darunter dokumentieren frühere Zwischenstände.


## Aktueller Modifikator- und Einzelziel-DoT-Anschluss

Verbrennen sowie die Katalogmodifikatoren für Schaden, Mana, Castzeit, Cooldown
und Dornige-Eisranken-Name sind angeschlossen. 56 JavaScript-Tests und 20 native
Testgruppen bestanden, auch im installierten Spielprojekt. Die aktuelle
[Restansicht](single-target-runtime.md) enthält ausschließlich verbleibende Arbeit;
[abgeschlossene Pakete](single-target-runtime-completed.md) sind separat abgelegt.

## Abgeschlossenes Spezialmechanikpaket

Kunai, Hinterhältiger Pfeil, Innere Unruhe und Bis in den Tot sind vollständig
angeschlossen und im Spielprojekt installiert. Kopfschuss und Durchdringender
Schuss nutzen ebenfalls den physischen Projektilpfad. 54 JavaScript-Tests und
19 native Testgruppen bestanden, einschließlich Wiederholung im installierten
Projekt. Zielschuss 130 ist unzugeordnete Reserve, kein fehlender Klassenskill.
Aktuelle Restliste: [Einzelzielmechaniken](single-target-runtime.md).

## Präzisierung der Einzelzielmechaniken

Der aktuelle Einzelzielabgleich steht in [Einzelzielmechaniken](single-target-runtime.md).
Blutklinge, Lebenssauger, Zorn des Henkers, Strafendes Licht und Lichtgefängnis
haben dort konkrete Anschlüsse; Schädelspalter, Sturmklinge und Überschallklinge
verwenden zusätzliche Einzelzielpfade. Entzugspfeil-Heilung war bereits vorhanden.
Die nachfolgende ältere Gesamtmatrix ist keine Liste neu zu klärender Regeln.
Gruppenempfänger und Begleiter bleiben eigene Arbeitspakete.

## Neuer Ausführungsstand: sechs weitere Passive

Wiederaufladung 123 (5/8/12 Sekunden) und Ausbrennen 214 sind nativ angeschlossen.
Ausbrennen gewährt permanent 4–40 M-Angriff und verbraucht alle 1,5 Sekunden
18–72 HP. Der Nutzer erlaubt ausdrücklich tödlichen Verbrauch; normaler Tod,
Speicherung, Wiederbelebung und erneuter Eintritt sind geprüft. Verbrauch setzt
weder während Tod/Abmeldung fort noch holt er diese Zeit nach. Regeneration
wird durch diese Ressourcenkosten nicht zusätzlich pausiert. Wiederaufladung
wirkt in Angriffs-, Heil- und Buffpfaden; die Anzeige zeigt die effektive
Abklingzeit. Negative Cooldowns werden auf null begrenzt.

Adrenalin 6, Erwachen 42, Überlebenswille 114 und Ewiger Sieger 176 sind an
eigene Angriffsauslösungen einschließlich Autoattacks angeschlossen. Chancen,
HP-Schwellen, Werte und interne Cooldowns stammen aus dem Katalog. Temporäre
Boni laufen über die bestehenden Buff-/Speicherpfade, Erwachen reduziert
tatsächlichen eingehenden Schaden. Exakt 30 Prozent HP erfüllt die Bedingung
„unter 30 Prozent“ nicht. Vitalitätsbonus heilt nicht. Passive Fähigkeiten
können nicht über eine manipulierte Hotbar manuell aktiviert werden.

59 gezielte Backendfälle plus ein Seed-Kompatibilitätstest bestanden;
15 native Testgruppen prüfen neue Mechaniken und Regressionen. Installationen
mit Sicherung unter tmp/permanent-passives-installed.json und
tmp/triggered-passives-installed.json. Persönliche Spielabnahme bleibt offen.
Von ursprünglich 24 Sonderpassiven ohne Spielpfad sind jetzt sieben angeschlossen
und 17 verbleiben; die zusätzlichen Sonderanteile bestehender Wertepassiver
bleiben separat. [Arbeitsliste der Spielanbindung](passive-runtime-worklist.md).


## Aktueller Anschluss: Opfergabe und Aurafeld

Opfergabe 83 ist inzwischen im nativen Angriffspfad angeschlossen: einmalige,
gemeinsame HP-/Mana-Zahlung bei erfolgreicher Auslösung, Ablehnung bei tödlichen
Kosten und Bonus auf den gesamten Angriffsskillschaden. Direkte Treffer,
Zauberprojektile und Pfeilwellen verwenden diesen Pfad; weitere Treffer/Wellen
zahlen nicht erneut. Autoattacks, Heilungen und Buffs bleiben ausgeschlossen.
HP-Ressourcenkosten pausieren nicht die normale Regeneration. Der Bonus wird
auch in unterstützte DoT-Snapshots übernommen, ohne eine weitere Zahlung pro Tick.

Aurafeld 108 beendet verbleibende Aura-Heilticks bei eigenen Angriffen, dem
tatsächlichen Start einer anderen aktiven Fähigkeit und handlungsunterbrechender
Kontrolle (Stun-Arten oder Fähigkeitensperre). Reine Fesseln und eingehender
Schaden beenden es nicht. Ein abgelehnter erneuter Klick auf das noch abklingende
Aurafeld lässt die bestehende Heilung weiterlaufen.

54 gezielte Backendtests und zehn native Testgruppen bestanden. Das Paket ist
mit Sicherung im lokalen Spielprojekt installiert; persönliche Spielabnahme
bleibt offen. Installationsmanifest: `tmp/attack-passives-installed.json`.
Die folgenden ursprünglichen Zählungen sind als Bestandsaufnahme zu lesen:
Von den 24 Sonderpassiven ohne Ausführung ist Opfergabe nun angeschlossen;
23 verbleiben. Die 43 Wertepassiven können zusätzlich offene Sonderanteile haben.

Stand: 31. Oktober 2026. Der Katalog und die Lernverwaltung sind weit ausgebaut.
Der größte Restumfang liegt in der tatsächlichen Ausführung der Skillmechaniken,
ihrer Darstellung und dem Zusammenspiel der Systeme. Der erste spielbare
Teilumfang ist deutlich kleiner als der vollständig definierte Katalog.

Diese Arbeitsliste dient zum begrenzten Abschließen bestehender Bereiche.
Sie erweitert keine Skillregeln und beauftragt keine neuen Animationen.
Version bedeutet den lokal geprüften Entwicklungsstand; Mehrclient-, Ausfall-,
Cooking- und spätere Serverabnahme bleiben eine eigene Phase.

## Umfang und belastbare Zahlen

| Gegenstand | Aktueller Stand |
| --- | --- |
| Unterschiedliche Skilldefinitionen | 261 |
| Davon mindestens einer spielbaren Klasse zugewiesen | 245 |
| Derzeit nicht zugewiesene Reserve | 16 |
| Klassen und Skills je Klasse | 13 Klassen mit jeweils 32 Skills; gemeinsame Skills zählen je Klasse, im Katalog einmal |
| Zugewiesene aktive Skills einschließlich Buffs und Bewegung | 178 |
| Aktive Skills mit einem angeschlossenen Ausführungspfad | 91: 45 Angriffe, 39 Buffs auf dem Anwender, 7 Selbstheilungen |
| Aktive Skills ohne angeschlossenen Ausführungspfad | 87: 74 sonstige aktive Skills, 10 Spezialbuffs, 3 Bewegungsfähigkeiten |
| Zugewiesene Passive | 67; davon 43 mit exportierten permanenten Wertespalten und 24 ohne diesen Wertepfad |
| Erstes Lernlevel und Skillpunktkosten | Für alle zugewiesenen Klassenvarianten vorhanden; keine fehlenden oder über dem Ranglimit liegenden Vorgänger in diesem Abgleich |
| Weitere Lernränge | In der anschließenden Sitzung durch die Viertel-/Hälfteregel entschieden und als Laufzeitpolicy 2 umgesetzt; historische pending-Marker sind keine zusätzliche Charakterlevelsperre |
| Explizit zugeordnete Skillbilder | 90 insgesamt, davon 89 für aktuell zugewiesene Skills; 156 zugewiesene Skills verwenden den generischen Fallback |

Ein Ausführungspfad ist kein fertiggestellter Skill: Ein Angriff kann bereits
Schaden verursachen, während Lebensraub, Flächenverteilung, Ausrüstungsvoraussetzung
oder eigener Effekt fehlen. Auch die 43 Passiven mit Wertespalten sind nicht
automatisch vollständig umgesetzt; Zusatzmechaniken müssen gesondert stimmen.
Die 24 anderen Passiven brauchen etwa Trigger, Begleiter, Seelen oder eine
besondere Wechselwirkung statt eines bloßen Attributbonus.

Die Zahlen stammen aus den aktuellen Exportfunktionen für sämtliche
Klassenvarianten und lernbaren Ränge. Der Katalog wurde feldgenau gegen die
Entwicklungsdatenbank geprüft: 261 Definitionen und IDs stimmen überein.

## Unterschied zwischen Animation und Effekt

Eine Charakteranimation bewegt Körper, Hände, Beine und gegebenenfalls Waffen.
Die Skillanimation ist die konkrete Anwendung einer solchen Bewegung beim Skill:
beispielsweise Bogen spannen, Schildstoß oder Zaubergeste. Ein Skilleffekt ist
die sichtbare Magie beziehungsweise Darstellung: Feuer am Pfeil, Lichtkugel,
Heilnebel oder Bodenkreis. Die Spielmechanik bestimmt unabhängig davon Schaden,
Heilung und Zustände; ein schön sichtbarer Eisstrahl friert keinen Gegner ein,
solange die Mechanik fehlt.

Mehrere Skills dürfen eine Bewegungsfamilie und mehrere Effekte gemeinsame
Materialien verwenden. Deshalb entsprechen 98 fehlende Ausführungspfade weder
98 neuen Animationen noch 98 eigenständigen Effektpaketen.

## Skillanimationen und Effekte

Vorhanden sind die abgestimmten Wind- und Orb-Gesten, kurze Buff-/Brace-Gesten,
drei Zauber-Autoattack-Clips, Schildstoß und die Start-/Lauf-/Abschlussphasen
des Schildansturms. Wind ist ein vorhandener separater Prototyp; daraus folgt
keine fertige Zuweisung an alle Windskills. Fünf Schildskills verwenden bereits
die neuen Bewegungen. Weitere 14 retargetete Mixamo-Kandidaten sind gesichtet,
aber keine 14 fertig eingebauten Skills.

| Konkreter Restumfang in bereits angeschlossenen Pfaden | Umfang |
| --- | --- |
| Körperbewegung für gewöhnliche direkte Nahkampfangriffe | 8 Skills: 11, 17, 27, 61, 77, 96, 234, 251 |
| Körperbewegung und Waffenabwurf für Jägerangriffe | 6 Skills: 37, 51, 86, 88, 97, 121; Pfeile und VFX sind vorhanden, der Code dreht bisher die Figur ohne Bogenmontage |
| Zauberbewegung des Heilers | 7 Skills: 41, 58, 64, 71, 78, 108, 124; Empfängereffekt und Zauberbewegung getrennt gestalten |
| Körpergeste bei weiteren angeschlossenen Buffs | 11 Definitionen haben über ihre ausgewerteten Ränge keine der vorhandenen Bewegungs-/Körperbuff-Gesten zugeordnet: 74, 152, 157, 166, 178, 193, 194, 197, 225, 236, 242 |
| Eigenständige Darstellung statt allgemeiner Magiekugel | 15 der 17 angeschlossenen magischen Angriffe zusätzlich zu Energieschlag und Dunkler Impuls; Elemente, Fesseln, Eis, Blitz und Bann müssen erkennbar werden |
| Selbstheilung mit noch fehlender Effektfamilie | Strahlendes Aurafeld 108 hat Heilimpulse, aber keinen Style in der aktuellen HealingVisual-Zuordnung |
| Magische Buffdarstellung | Gemeinsame magische Angriffs-/Schutzfamilien fehlen; nicht für jeden Buff einen Einzelentwurf anfangen |
| Skillbilder | 156 aktuell zugewiesene Skills ohne eigenes freigegebenes Bild im Zuordnungsmanifest |

Damit haben bereits im aktuellen 80er-Ausführungsumfang 32 Definitionen keine
zugeordnete Körpergeste. Das ist eine Zahl fehlender Zuweisungen, keine Zusage
über 32 neu zu produzierende Clips. Bei Volles Potential 163 und Attentäter 238
variiert die vorhandene Körperbuffdarstellung zusätzlich mit Klasse/Rang.
Giftpfeil und Vorfahren können eigene Pfeilwirkungen beziehungsweise Astralfiguren
haben, obwohl eine Aktivierungsgeste fehlt.

Gelber Bewegungsbuff, roter körperlicher Angriffs- und orangefarbener Schutzbuff
sowie Jäger-Pfeilvarianten sind vorhanden. Sechs der sieben Selbstheilungen sind
einer der vier Heil-Effektvarianten zugeordnet. Wiederherstellung ist inzwischen
kompiliert und installiert; ältere Notizen „Port noch ausstehend“ sind überholt.
Die große Level-Up-Darstellung ist separat ab 14 → 15 angeschlossen und gehört
nicht zur Anzahl der Skillgesten.

Noch zu schließen sind Release an Hand/Waffe, Trefferzeitpunkt, Castzeit,
Animationstempo, Rückkehr und Unterbrechungen. Im allgemeinen Magiepfad wird die
Orb-Geste derzeit direkt über die Castzeit beschleunigt; kurze beziehungsweise
sofortige Casts brauchen eine bewusste Animationsregel. Schildangriffe trennen
diese Phasen bereits. Ein vorhandener Effekt oder Import ersetzt die persönliche
Sichtabnahme nicht.

Für alle 178 aktiven Skills gibt es noch keine vollständige verbindliche
Zuordnung zu Bewegungs- und Effektfamilien. Eine seriöse Gesamtzahl der noch
zu bauenden Clips oder VFX-Pakete entsteht erst aus dieser Zuordnung.

## Charakteranimationen

Grundbewegung im laufenden Testcharakter, Atemebene und Todesbewegung sind
vorhanden. Eine vollständige Abnahmematrix je vorgesehener Waffenhaltung fehlt.
Die konkrete Anzahl fehlender allgemeiner Clips ist deshalb noch nicht bestimmt.

- [ ] CA1 Pflichtumfang je verwendeter Waffenhaltung festlegen: Idle, Gehen/Laufen,
  Start/Stopp, Richtungswechsel und Wechsel zwischen Bewegung und Angriff.
- [x] CA2a Mechanischen Nahkampf-Autoattack-Pfad ergänzen. Nach der anschließenden
  Nutzerfreigabe sind Butcher, Abenteurer, Schamane, Druide, Ritter, Gladiator
  und Schurke angeschlossen. Zusammen mit vier Magieklassen und Jäger sind
  zwölf Klassen abgedeckt; der Seelenjäger braucht noch den Armbrustpfad.
- [ ] CA2b Passende Waffenbewegungen über die neue Hand-/Kontaktzeit-Anschlussstelle
  zuordnen und persönlich abnehmen. Zwei versetzte Doppelwaffentreffer sind
  mechanisch vorhanden, aber noch keine fertige Waffenanimation.
- [ ] CA3 Tatsächlich benötigte Treffer-, Kontroll-, Aufsteh- und
  Wiederbelebungsübergänge festlegen; vorhandene Kandidaten gezielt nutzen.
- [ ] CA4 Rolle 14, Dash 21 und Doppelsprung 25 samt Bewegung/Kollision,
  Ausdauerkosten und Körperbewegung anschließen.
- [ ] CA5 Fußkontakt, Waffenhaltung, weitere vorgesehene Skelette und Übergänge
  prüfen. Die aktuelle Mannequin-Lösung ist keine Freigabe sämtlicher Körperformen.

Monsteranimationen gehören in Monster; ihre Anzahl wird nicht als fehlende
Spieleranimation gerechnet. Begleiter erhalten ebenfalls eine eigene Matrix.

## Charakterwerte jenseits von Equipment

Getrennte Klassenbasis, Attribute, Levelzuwachs, permanente Wertepassive, aktive
Eigenbuffs, HP/Mana-Begrenzung und Regeneration sind angeschlossen. Quellen
werden über ihre ID ersetzt/entfernt statt unkontrolliert addiert. Level und XP
werden serverseitig verarbeitet. Treffer-, Ausweich-, Block-, Durchdringungs-
und Critwerte sind im Kampf aktiv; alte Dokumenttexte mit „Formel noch offen“
sind teilweise überholt.

- [ ] CW1 Bedingte Passive und Sonderwirkungen schließen. 24 Passive haben
  keinen gewöhnlichen permanenten Wertepfad; auch stattragende Passive können
  Zusatzmechaniken vermissen. Beispiel Ungebrochen 177: Willenskraft wird
  exportiert; der permanente physische Skillschadensbonus ist inzwischen
  angeschlossen. Die letzte Kampfphase bleibt umzusetzen.
- [ ] CW2 Vergessener Zauber 222 vollständig verbinden: Zielskill auswählen und
  speichern, effektive Bonusstufe in den tatsächlichen Spielpfad übernehmen,
  Attribute einmal abbuchen. Die Berechnungsbibliothek existiert; der aktuelle
  Lern-/Rangtransport benutzt gelernte Ränge direkt. Aktuell können die
  Attributabzüge bereits wirken, ohne dass der eigentliche Bonus angeschlossen ist.
- [ ] CW3 Wut, Seelenfragmente und deren Erzeugung/Verbrauch/Speichergrenzen
  anschließen. Kosten sind vielfach bereits definiert; fehlendes flaches Mana
  bedeutet bei diesen Skills keine fehlende Kostenentscheidung.
- [ ] CW4 Gruppenbuffs, Gruppenheilung und Begleiterwerte anbinden. Aktuelle
  Gruppenbuff-/Heildefinitionen wirken im implementierten Teilpfad nur auf den
  Anwender, soweit nicht ausdrücklich gesperrt.
- [ ] CW5 Ressourcenrabatte, Wechselwirkungen und Attributtausch im echten
  Spielpfad ausführen, etwa Gute Reflexe 183 und Bis in den Tot 175.
- [ ] CW6 Agilität → Bewegungstempo klären, falls die vorgemerkte kleine
  Zusatzwirkung gewünscht bleibt. Sie ist im Attributmodell ausdrücklich offen.
- [ ] CW7 Testabweichungen gegen aktuelle Regeln bereinigen. Der letzte volle
  JavaScript-Lauf hatte 613 bestandene und 68 fehlgeschlagene Tests; aktuelle
  Skilldaten nicht auf historische Snapshots zurückändern.

Equipmentzuordnung, Waffenbedingungen, Sockel, Steine, Verbesserungen und
deren Quellenbeiträge bleiben das bekannte eigene Ausrüstungspaket. Das
Quellensystem ist dafür vorbereitet; echte angelegte Gegenstände sind dadurch
noch nicht angeschlossen. Faith/Victim als alte Angriffsattribute werden nicht
wieder eingeführt.

## Schadenssystem und tatsächliche Skillmechaniken

Die gemeinsame serverseitige Angriffskette für physische und magische Treffer
ist vorhanden: Ziel-/Reichweitenprüfung, Schaden, Rüstung, Treffer/Ausweichen,
Block/Durchdringung und Crit. Laufende DoTs würfeln nicht bei jedem Tick erneut
Treffer oder Crit. Unterstützte Debuffs haben Refresh-/Stapelregeln und werden
bei Tod/Reset entfernt. Persönliche Schadenszahlen und DPS-Puppen sind vorhanden.

15 Angriffsdefinitionen transportieren bereits gemeinsame Debuffdaten. Darunter
sind Wasserfesseln, Eisranken, Eislanze, Brecher der Deckung/des Geistes,
Holzspalter, Präzisions-/Schockschuss, Schildsturm, Windfesseln, Lichtgefängnis,
Bannmagie und Ewiges Eis. Ältere Checklisten, die pauschal alle Debuffs als
fehlend aufführen, sind nicht mehr aktuell.

- [x] KA1a Nahkampf-Autoattacks für sieben Klassen mechanisch anschließen und
  nativ prüfen: zweimeterige Oberflächenreichweite, eigener Kontaktzeitpunkt,
  bei Gladiator/Schurke zwei versetzte 100/90-Treffer mit Abbruchprüfung.
- [ ] KA1b Die acht gewöhnlichen Nahkampfskills sowie Autoattack-Waffenbewegungen
  und deren visuelle Kontaktabnahme schließen; Equipmentbedingungen separat.
- [ ] KA2 Flächen, Kegel, Linien, Wellen und Mehrfachangriffe als wiederverwendbare
  Trefferwege bauen; Zielverteilung/Limit und Treffer pro Ziel explizit machen.
  Salve besitzt Wellen, aber noch keine fertige Verteilung über ein Gegnergebiet.
- [ ] KA3 Schilde, Schadensabsorption, Lebensraub, Ressourcenverbrauch, Reflexion,
  Unverwundbarkeit und entsprechende Filter/Endbedingungen integrieren.
- [ ] KA4 Triggerpassive, garantiert/bedingt kritische Spezialtreffer,
  schadensabhängige Heilung und Schadenswiederholung vollständig anschließen.
  Blutklinge 17 und Zorn des Henkers 234 sind inzwischen angeschlossen;
  tatsächliche weitere Ausnahmen stehen im Einzelzielabgleich.
- [ ] KA5 Aggroverwaltung, feste Aggro, Provozieren und Zielwechsel gemeinsam mit
  der Gegner-KI schließen. Das aktuelle Reagieren auf Angreifer ersetzt keine
  vollständige Mehrspieler-Aggroliste.
- [ ] KA6 Bewegungsangriffe, Rückstoß, Heranziehen/Fesseln, Kombinationen und
  Abbruchzustände mit ihrer jeweiligen Mechanik ausbauen.
- [ ] KA7 Gruppen-/Begleiterempfänger und Sichtbarkeitsregeln ergänzen;
  unsichtbare Verbündete dürfen durch Heil-VFX nicht für Außenstehende aufgedeckt werden.
- [ ] KA8 Abschließend Mehrclientkampf, gleichzeitige Treffer, Lebenszyklus,
  hohe Gegner-/Effektzahlen und Serverversion prüfen. Aktuelle Serverautorität
  und erfolgreiche Einzeltests sind Grundlagen, keine vollständige Lastabnahme.

PvP und spezielle Bossregeln sind spätere eigene Umfänge. Sie müssen nicht die
erste funktionierende PvE-Version blockieren. Monster-Skills werden später an
die gleichen Kampfgrundlagen angeschlossen und zählen nicht als bereits
fertige Spieler-Skills.

## Offene Werte und Regelentscheidungen

Die aktuellen Daten enthalten bei 54 zugewiesenen Definitionen mindestens eine
explizite pending-Markierung außerhalb der allgemeinen späteren Lernlevel.
Das sind überwiegend Details wie Trefferzeit, Fläche oder Bossverhalten;
es bedeutet nicht 54 Skills ohne Grundwerte. Zusätzlich nennen manche aktuellen
Beschreibungen noch offene Fragen ohne strukturiertes pending-Feld.

| Skills | Noch zu klären beziehungsweise bewusst einzugrenzen |
| --- | --- |
| Alle mehrstufigen Skills | Inzwischen entschieden: Viertelschwelle zum ersten Lernen, Hälfteschwelle für den Ausbau über die eigene Hälfte, bestehendes erstes Charakterlevel und SP weiterhin erforderlich; siehe skill-learning-rules.md |
| Ätherregen 9 | Schadensbasis der Heilberechnung, Auswahl des Hauptziels und Startfläche |
| Ewiges Eis 46 und Kugelblitz 69 | Entschieden und gespeichert: Wasser-Vortrefferboni entfernt. Ewiges Eis behält seine eigenständige Einfrierchance von 50 % |
| Feuer der Verdammten 48 | Bewegter/fester Feldmittelpunkt, Schadensbasis und Lebensdauer des Slow |
| Kettenschuss 63 | Aktuelle Mechanik neu zu entwerfen. Boss-Überflug samt verlängerter Luftphase vorerst zurückgestellt; eventuell später in passenden Bossphasen, sobald das Bossverhalten feststeht. Alte Katalogbeschreibung ist keine aktuelle Umsetzungsfreigabe. Siehe data/balancing/chain-shot-deferral-decision.json. |
| Kunai Todesstoß 70 | Gespeichert: regulärer Cooldown nach Ablauf des Anwendungsfensters unabhängig von verbrauchten Stößen. Fenster 1,5 Sekunden einschließlich Endpunkt, Mindestabstand 0,5 Sekunden. Jeder Stoß prüft die Lebensschwelle neu. Nativ angeschlossen und installiert; PvP-Faktor separat später. |
| Opfergabe 83 | Geklärt und gespeichert: nur offensive Skills, einmaliger Lebenspreis mit Mana bei Auslösung; tödliche Kosten verhindern die Anwendung. Regulärer Bonus auf gesamten Angriffsskillschaden, keine Wirkung auf Autoattacks oder nicht offensive Fähigkeiten. |
| Seelenernte 105 | Zusätzliche Schaden-/Heilskalierung nach Trefferzahl; aktueller fester Heilwert und Fragmentgrenzen stehen bereits fest |
| Aurafeld 108 | Geklärt und gespeichert: eigene Angriffe, jede andere aktive Fähigkeit, jede Betäubung und andere aktive Handlungen unterbrechende Kontrolle beenden das Feld. Reine Fesseln/Bewegungssperren, Bewegung und erlittener Schaden nicht. Ende ansonsten nach regulärer Laufzeit. |
| Tamen 133 und Lernlimits | Kreaturengrundchance, Bindungssteinzuordnung/-verbrauch, Distanz/Abbruch; zweite Spezialklasse der Taming-Familie offen |
| Innere Unruhe 169 | Inzwischen entschieden und im Entwicklungskatalog: einmaliger gleichverteilter Ganzzahlwurf bei Buff-Aktivierung, unverändert für die gesamte Buffdauer. Magische Skilltreffer und DoT-Ticks erhalten den Bonus; Autoattacks und Begleiter ausgeschlossen. Sonderbuff-Ausführung einschließlich gespeichertem Aktivierungswurf ist angeschlossen und installiert. |
| Bis in den Tot 175 | Inzwischen entschieden: absolute aktuelle HP erhalten, nur auf ein niedrigeres Maximum begrenzen. Buffende erhöht nur das Maximum, ohne Heilung. Generelle HP-Begrenzung vorhanden; der eigentliche Attributtausch ist einschließlich gespeichertem Aktivierungssnapshot angeschlossen und installiert. |
| Hinterhältiger Pfeil 184 | Inzwischen entschieden und im Entwicklungskatalog: separater Markierungswurf nach erfolgreichem Pfeiltreffer, 50–60 % Chance, 5–15 Sekunden sammeln, 60–75 % wiederholen; Zwischenränge linear. Cooldown vorerst 120–102 Sekunden. Schadenssammlung/-wiederholung ist im Spielpfad angeschlossen und installiert. |
| Aurora Wellen 211 | Trefferfrequenz und Bewegung des Feldmittelpunkts |
| Lichtgefängnis 218 | Licht-Schadensschule/Verwundbarkeit anschließen; Bossinteraktion festlegen |
| Seelenbegleiter 226, Morrak 237, Naturgeist 244 | Ressourcen bei Werteänderungen; bei Morrak zusätzlich Aggro und Fernkampfreichweite |
| Wilde Bindung 246 und Rudelangriff 249 | Zuordnung magischer Begleiterangriffe, Vorbereitung des Rudelangriffs |
| Erdsäule 258 | Treffer-/Plattformgeometrie und Rückstoßresistenz |
| Donnernde Lanze 23 | Zusätzliche Castzeit vor der Animation: aktuell 0,1 Sekunden als expliziter Prototyp-Fallback; fünf Meter Ansturmreichweite ebenfalls vorläufig |
| Weitere Nahkampf-/Flächenskills | Trefferzeitpunkte, finale Flächenform, Reichweite und gegebenenfalls Gegnerlimit beim jeweiligen Anschluss abstimmen |

Nicht wieder als offen behandeln: Geheiligte Barriere 228 hat inzwischen Lernlevel
37 und konkrete Werte; Durchhalten 145 ist als permanente Stärke-/Vita-Passive
definiert; Lebenstransfer 250 hat Heilimpulse, HP-/Manakosten und Zeitstaffel.
Deren tatsächliche Ausführung kann trotzdem noch fehlen. Alte Fachnotizen mit
anderen Aussagen werden nicht als neue Werteentscheidung übernommen.

Zusätzliche effektive Ränge über die gespeicherte globale Definition hinaus
sind bei sechs zugewiesenen Skills nicht vollständig fortgesetzt:
70, 88, 135, 246, 250 und 251. Bekannte lernbare Ränge funktionieren;
Erweiterungen dürfen keine Werte erfinden. Die ältere Zehnerliste in
`skill-progression.md` ist durch den aktuellen Katalog teilweise überholt.

## Weitere aktuell begonnene Bereiche

Auf dem Board stehen acht Karten in In Progress, nicht nur das Skillsystem und
seine direkten Abhängigkeiten.

| Bereich | Vorhanden | Noch fehlender Entwicklungsumfang |
| --- | --- | --- |
| Monster einschließlich KI | Serverseitige Kreaturenbasis, drei Testgegner, aktive/passive Aggro, Angriff, Rückkehr/Heilung, Tod/Respawn | Reguläre Arten vollständig laden, Modelle und Animationen, Navigation/Hindernisse, Mehrspieler-Aggro und Zielwechsel, Gegnerfähigkeiten, vereinbarten Versionsumfang festlegen |
| Spawnsystem | Feste Dev-Spawns und Testrespawn | Datengetriebene Gebiete, Population/Limits/Verteilung, Wiederanlauf; Ressourcen-/Sammelobjekte separat an dieselbe Spawnverwaltung anschließen |
| Währung Händler Spielerhandel | Gold und geprüfter Händlerverkauf | Kaufen, Mengenwahl/Bedienung, sicherer Spielerhandel; Auktionshaus später. Kein direkter Blocker für das nächste Skillpaket |

Monster und Spawns liefern Ziele und den Gegnerkreislauf. Für die weitere
Skillentwicklung reicht zunächst die vorhandene Testgrundlage; dafür müssen
nicht alle Monsterarten und Weltgebiete fertig werden.

## Empfohlene Abarbeitung

Verbindliche Reihenfolge nach Nutzerfeedback vom 31. Oktober 2026. Sie ersetzt
die erste Empfehlung, das Heilungspaket beziehungsweise Flächen zuerst auszubauen.

1. **Offene Werte und Regelentscheidungen zuerst:** Die oben genannten
   Datenfragen gemeinsam klären. Die globale Lernregel ist inzwischen verbindlich
   als Viertel-/Hälfteregel mit freiem Einstieg über Rassenskill Rang 1 umgesetzt;
   siehe [Lernregeln im Skillbaum](skill-learning-rules.md). Die übrigen Wertefragen
   bleiben vor dem Passivpaket zu bearbeiten.
2. **Unvollständige Passive zuerst umsetzen:** Alle 67 zugewiesenen Passiven
   betrachten, insbesondere die 24 ohne einfachen permanenten Wertepfad sowie
   fehlende Zusatzanteile der übrigen 43. Bedingte Werte, Trigger und Berechnungen
   vorbereiten; fehlende Wut-/Seelen-/Begleiterlaufzeit nicht als bereits spielbar
   ausgeben. Ungebrochen und Vergessener Zauber gehören ausdrücklich dazu.
3. **Einzeltreffer und ihre mechanischen Wirkungen schließen:** Schaden,
   Abwehrsenkung, Festhalten und andere Zustände sowie Spezialmechaniken wie
   Lebensraub fertig anbinden. Visuelle Animationen/VFX müssen dafür noch nicht
   vollständig fertig sein. Mechanischer Effekt und visuelle Darstellung getrennt
   dokumentieren. Zuerst bestehende In-Progress-Bereiche abschließen.
4. **Flächen und Mehrfachangriffe spät:** Erst nach den übrigen einschlägigen
   Einzeltreffermechaniken. Sie dürfen vor Fertigstellung sämtlicher Animationen
   entstehen. Nicht mit einem neuen Flächenpaket die nächsten Arbeiten beginnen.
5. **Sonderressourcen spät:** Vollständige Wut-/Seelenlaufzeit erst gegen Ende,
   vor oder nach den Flächen. Diese genaue Reihenfolge ist noch nicht festgelegt;
   notwendige passive Berechnungen dürfen vorher vorbereitet werden.

Gruppenwirkung wird beim Bereich Soziale Funktionen/Gruppen geführt. Das
Skillsystem liefert Definitionen und Anschlussstellen; echte Empfängerverteilung
und Mehrcharakterprüfung beginnen mit dem Gruppensystem. Begleiterwirkung,
Beschwörung und Taming werden beim Begleitersystem vollständig umgesetzt und
getestet; Werte, Kosten, Dauer und Darstellungsentwürfe können vorher entstehen.
Rolle, Dash und Doppelsprung bleiben vorgemerkt, weil der Nutzer Änderungen plant.
Diese Planung startet keinen dieser zurückgestellten Bereiche.

Alle 11 Reserve-Skills bleiben außerhalb der aktuellen Abarbeitung. Definitionen
und zugehörige Bilder bleiben erhalten. Ob und welche später gelöscht werden,
wird gesondert mit Begründung entschieden; jetzt keine Löschung.

Der vom Nutzer als einfaches Festhalten genannte Ketten-Skill wird bei der
Werteklärung anhand seiner Nummer zugeordnet. Kettenschuss 63 enthält derzeit
zusätzlich Heranzieh-/Ankerregeln und wird durch die Planung nicht stillschweigend
in einen reinen Root umdefiniert.

## Prüfungen und Quellen

Neu für diese Bestandsaufnahme: Datenbankabgleich aller 261 Definitionen,
Klassen-/Rangexport ohne Berechnungsfehler, Prüfung der vorhandenen Vorgänger
und Punktkosten, 46 gezielte JavaScript-Tests und zwölf native Regressionen
aus `TestHunterEffects.ps1`, jeweils bestanden. Das sind keine neuen
persönlichen Gameplayfreigaben. Die jüngsten fünf nativen Heilungs-/Level-Up-
und Werte-/Inventarprüfungen stammen aus der vorausgehenden Einspielrunde.

Kanonische Grundlagen: `data/skills.json`, `data/class-templates.json`,
`services/characterSkills.js`, `services/projectileSkills.js`,
`services/buffSkills.js`, `services/healingSkills.js`, `services/passiveStats.js`,
`services/targetDebuffs.js` und die entsprechenden nativen Ausführungspfade.
Zuordnungsquelle für Icons: `unreal/UI/Icons/Skills/assigned-icons.json`.
Aktueller Boardabzug: `tmp/skill-audit-board.json`; Testprotokolle:
`tmp/skill-audit-tests.log`, `tmp/hunter-effects-native.log`.

Die reproduzierbare Auszählung steht in `scripts/auditSkillSystem.js`, ihr
vollständiges Ergebnis in `data/reports/skill-system-audit.json`.

## Klassenübersicht und Skillliste

Die folgende Matrix zählt Definitionen je Klasse. Ausführung zählt nur den
angeschlossenen Pfad, keine Vollständigkeit sämtlicher Wirkungen. Passive
Wertespalten werden separat gezählt.

| Klasse | Skills | Aktive mit Pfad | Aktive ohne Pfad | Passive mit Wertespalten |
| --- | ---: | ---: | ---: | ---: |
| Gladiator | 32 | 6 | 13 | 9 |
| Kräuterkundler | 32 | 9 | 10 | 7 |
| Abenteurer | 32 | 6 | 12 | 8 |
| Butcher | 32 | 8 | 12 | 8 |
| Schurke | 32 | 6 | 15 | 8 |
| Seelenjäger | 32 | 5 | 15 | 9 |
| Ritualist | 32 | 4 | 13 | 6 |
| Druide | 32 | 9 | 9 | 8 |
| Heiler | 32 | 11 | 9 | 8 |
| Schamane | 32 | 5 | 13 | 8 |
| Luminet | 32 | 7 | 13 | 8 |
| Ritter | 32 | 11 | 6 | 10 |
| Jäger | 32 | 11 | 9 | 9 |

### Zugewiesene Skills einzeln

„Fehlt“ bezeichnet hier den Anschluss an den aktuellen Spielpfad. Katalogwerte können bereits vollständig definiert sein. Die Spalte Darstellung nennt die vorhandene Zuordnung oder einen konkret erkennbaren nächsten Schritt. Persönliche Freigaben stehen weiterhin in den jeweiligen Fachnotizen.

| Nr | Skill | Aktueller Mechanikpfad | Darstellung oder nächster Anschluss | Bild |
| ---: | --- | --- | --- | --- |
| 1 | Erleuchtung | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 2 | Überleben | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 3 | Abräumer | Physische Nahkampffläche angeschlossen | Gemeinsame Treffer-/Effektberechnung; Geometrie bestätigt | Darstellung separat |
| 4 | Abschöpfen | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 5 | Adaption | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 6 | Adrenalin | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 7 | Armbrusttraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 8 | Astralkörper | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 9 | Ätherregen | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 10 | Auf der Jagd | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 11 | Aufgeladener Schlag | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Waffenbewegung/Kontaktzeit fehlt | zugeordnet |
| 12 | Aufladung | Buff nur auf Anwender | Rot/Brace | generisch |
| 13 | Ausbruch der Wut | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 14 | Ausweichrolle | Bewegungsmechanik noch nicht angeschlossen | Bewegung/Kollision/Animation zusammen umsetzen | zugeordnet |
| 15 | Beben | Physische Nahkampffläche angeschlossen | Bestätigte Geometrie und vorhandene Wirkungen; Erdbrecher mit bossfestem Rückstoß | Darstellung separat |
| 16 | Wasserfesseln | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 17 | Blutklinge | Einzeltreffer und Lebensraub aus tatsächlichem Lebensschaden angeschlossen | Waffenbewegung/Kontaktzeit fehlt | zugeordnet |
| 18 | Bogenschießtraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 19 | Brecher der Deckung | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Schildbewegung vorhanden; persönliche Abnahme | zugeordnet |
| 20 | Brecher des Lichts | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 21 | Dash | Angeschlossen, nativ getestet und installiert; Gute-Reflexe-Rabatt 0,20 | Bewegung/Kollision/Animation zusammen umsetzen | generisch |
| 22 | Dolchtraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 23 | Donnernde Lanze | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen; Ansturm vorhanden; Reichweite/Cast-Vorlauf vorläufig | Schildbewegung vorhanden; persönliche Abnahme | generisch |
| 24 | Doppelschuss | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 25 | Doppelsprung | Bewegungsmechanik noch nicht angeschlossen | Bewegung/Kollision/Animation zusammen umsetzen | zugeordnet |
| 26 | Dual Axttraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 27 | Dunkler Schlag | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Waffenbewegung/Kontaktzeit fehlt | generisch |
| 28 | Eiserner Schild | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 29 | Eislanze | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 30 | Eisranken | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 31 | Elektrisches Feld | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 32 | Elementarenergie | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 33 | Energie Umwandler | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 34 | Energieausbruch | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 35 | Energieentladung | Physische Nahkampffläche angeschlossen | Gemeinsame Treffer-/Effektberechnung; Geometrie bestätigt | Darstellung separat |
| 36 | Energieschlag | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; Kugel-Arbeitsstand | zugeordnet |
| 37 | Entzugspfeil | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Pfeil-VFX vorhanden; Bogenbewegung fehlt | generisch |
| 38 | Erdbeben | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 39 | Erdbrecher | Physische Nahkampffläche angeschlossen | Bestätigte Geometrie und vorhandene Wirkungen; Erdbrecher mit bossfestem Rückstoß | Darstellung separat |
| 40 | Erlösendes Feld | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 41 | Erste Hilfe | Selbstheilung; andere Empfänger separat | Empfänger-VFX vorhanden; Heilerbewegung fehlt | generisch |
| 42 | Erwachen | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 43 | Erweiterung der Sinne | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 44 | Erweiterung des Geistes | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 45 | Erweiterung des Körpers | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 46 | Ewiges Eis | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen; Freeze/Schutz vorhanden; Wasserbonus entfernt | Orb-Geste; eigene Zauberdarstellung fehlt | generisch |
| 47 | Explosionspfeil | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 48 | Feuer der Verdammten | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 49 | Feuerball | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 50 | Feuerlanze | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | generisch |
| 51 | Feuerpfeil | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Pfeil-VFX vorhanden; Bogenbewegung fehlt | generisch |
| 52 | Glück des Narrens | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 53 | Gebundener Schuss | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 54 | Gefrierbrand | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 55 | Brecher des Geistes | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Schildbewegung vorhanden; persönliche Abnahme | zugeordnet |
| 56 | Geladener Nebel | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 57 | Gezielter Blitz | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 58 | Kuss der Aurora | Selbstheilung; andere Empfänger separat | Empfänger-VFX vorhanden; Heilerbewegung fehlt | zugeordnet |
| 59 | Göttlicher Schutz | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 60 | Hoffnungsschimmer | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 61 | Holzspalter | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Waffenbewegung/Kontaktzeit fehlt | generisch |
| 62 | Infernal Zyklon | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 63 | Kettenschuss | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 64 | Heilung | Selbstheilung; andere Empfänger separat | Empfänger-VFX vorhanden; Heilerbewegung fehlt | zugeordnet |
| 65 | Klingentornado | Sechs Gesamt-Einzeltreffer verteilt, je Ziel maximal drei | Native Ausführung und bestätigte Regeln angeschlossen | Darstellung separat |
| 66 | Kopfschuss | Physischer Projektilpfad und garantierter Crit angeschlossen | Mechanik und Darstellungsfamilie anschließen | generisch |
| 67 | Körperbeherrschung | Permanente Werte und bestehender Skill-Mana-Rabatt angeschlossen | Keine aktive Geste pauschal erforderlich | generisch |
| 68 | Kristallisierte Wasserspähre | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | generisch |
| 69 | Kugelblitz | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen; Alter Wasser-/Blitzzusatz entfernt | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 70 | Kunai Todesstoß | Kunai-Serie, Schwellenprüfung je Stoß, bedingter Bonus/Rüstungsignorierung und Cooldown ab Fensterende angeschlossen | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 71 | Lebensessenz | Selbstheilung; andere Empfänger separat | Empfänger-VFX vorhanden; Heilerbewegung fehlt | generisch |
| 72 | Lebenssauger | Einzeltreffer und gemeinsame feste/prozentuale Heilung nach tatsächlichem Schaden angeschlossen | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 74 | Festigung des Glaubens | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | generisch |
| 75 | Verstärkung des Körpers | Buff nur auf Anwender | Rot/Brace | generisch |
| 76 | Infernaler Kreuzschlag | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 77 | Mächtiger Hieb | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Waffenbewegung/Kontaktzeit fehlt | generisch |
| 78 | Göttliche Heilung | Selbstheilung; andere Empfänger separat | Empfänger-VFX vorhanden; Heilerbewegung fehlt | zugeordnet |
| 80 | Beweglichkeit | Buff nur auf Anwender | Gold/Geste | zugeordnet |
| 81 | Naturgewalt | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 82 | Schutz Aura | Buff nur auf Anwender | Orange/Brace | generisch |
| 83 | Opfergabe | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 84 | Lähmung | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 86 | Präzisionsschuss | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Pfeil-VFX vorhanden; Bogenbewegung fehlt | generisch |
| 87 | Rotier Schlag | Physische Nahkampffläche angeschlossen | Gemeinsame Treffer-/Effektberechnung; Geometrie bestätigt | Darstellung separat |
| 88 | Salve | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen; Wellen vorhanden; Gebietsverteilung offen | Pfeil-VFX vorhanden; Bogenbewegung fehlt | zugeordnet |
| 89 | Schädelspalter | Einzeltreffer und vorhandene Benommenheitsausführung angeschlossen | Mechanik und Darstellungsfamilie anschließen | generisch |
| 90 | Schattendolch | Angeschlossen und nativ geprüft; Sichtabnahme separat | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 91 | Schattenfalle | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 92 | Schattenschlag | Angeschlossen und nativ geprüft; Sichtabnahme separat | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 93 | Schildangriffstraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 94 | Schildstoß | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Schildbewegung vorhanden; persönliche Abnahme | zugeordnet |
| 95 | Schildsturm | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen; Ansturm/Benommenheit vorhanden; übrige Bedingungen prüfen | Schildbewegung vorhanden; persönliche Abnahme | generisch |
| 96 | Schmetterschlag | Physische Nahkampffläche angeschlossen | Bestätigte Geometrie und vorhandene Wirkungen; Erdbrecher mit bossfestem Rückstoß | Darstellung separat |
| 97 | Schockschuss | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Pfeil-VFX vorhanden; Bogenbewegung fehlt | generisch |
| 98 | Schockwelle der Regeneration | Physische Nahkampffläche angeschlossen | Gemeinsame Treffer-/Effektberechnung; Geometrie bestätigt | Darstellung separat |
| 99 | Schrei der Unterwelt | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 100 | Schwäche des Fleisches | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 101 | Schwerter des Lichtes | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 102 | Schwerttraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 103 | Seelenfessel | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 104 | Seelenqual | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 105 | Seelenernte | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 106 | Sprungschlag | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 107 | Stählerne Rüstung | Buff nur auf Anwender | Orange/Brace | generisch |
| 108 | Strahlendes Aurafeld | Selbstheilung; andere Empfänger separat | Aura-VFX und Heilerbewegung fehlen | generisch |
| 109 | Sturm der Wut | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 110 | Sturm des Feuers | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 111 | Sturmklinge | Ein physischer Einzelhit angeschlossen | Mechanik und Darstellungsfamilie anschließen | generisch |
| 112 | Tobender Sturm | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 113 | Tödlicher Tanz | Bewegte Zielkette angeschlossen | Bestätigte Mechanik mit vorhandener Trefferberechnung | Darstellung separat |
| 114 | Überlebenswille | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 115 | Überschallklinge | Einzeltreffer und vorhandene Paralyseausführung angeschlossen | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 116 | Unerschöpfliche Hoffnung | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 117 | Urteil des Himmels | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 118 | Vakuumimpuls | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 119 | Verbessertes Nachladen | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 120 | Reaper | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 121 | Verstärkter Pfeil | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Pfeil-VFX vorhanden; Bogenbewegung fehlt | zugeordnet |
| 122 | Voll Durchziehen | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 123 | Wiederaufladung | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 124 | Wiederherstellung | Selbstheilung; andere Empfänger separat | Empfänger-VFX vorhanden; Heilerbewegung fehlt | zugeordnet |
| 125 | Windfesseln | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 126 | Wirbelnde Klinge | Einmaliger Rundumtreffer, Radius 4 m, Variante B | Native Ausführung und bestätigte Regeln angeschlossen | Darstellung separat |
| 127 | Wutexplosion | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 128 | Wutklinge | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 131 | Zweihändiges Axttraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 132 | Zweihändiges Streitkolbentraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 133 | Tamen | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 134 | Bindung | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 135 | Kontrolle | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 136 | Beschwören | Ausgewählter Formationsbegleiter wird auf dem Dedicated beschworen. Abenteurer zwei gleichzeitig, übrige Klassen einer. Live mit Grauwolf-Platzhalter geprüft. | Bestätigten Spawn an die Portalvorlage aus `L_SummonPortalReview` anschließen. | generisch |
| 137 | Zurückrufen | Der Dedicated nimmt den ausgewählten aktiven Begleiter aus der Welt und behält den gespeicherten Fang. Live geprüft. | Bestätigten Rückruf mit dem freigegebenen Ablauf aus `L_RecallPortalReview` / `LS_RecallPortalReview` verbinden. Festes horizontales Portal, Höhe mindestens 200 cm über Boden und 100 cm über der Pet-Oberkante. | generisch |
| 138 | Zucht | Eigene Passivmechanik fehlt im Spielpfad; Pet-XP-Helfer vorhanden; Begleiter-Auszahlung fehlt | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 139 | Ausdauertraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 140 | Standhaft | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 141 | Eiserner Wille | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 142 | Ausweichtraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 143 | Immunität | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 144 | Rüstungstraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 145 | Durchhalten | Permanente Wertespalten; Sonderwirkungen separat; Permanente Stärke/Vitalität definiert | Keine aktive Geste pauschal erforderlich | generisch |
| 146 | List des Schurken | Buff nur auf Anwender | Rot/Brace | zugeordnet |
| 147 | Erweckung der Leidenschaft | Buff nur auf Anwender | Rot/Brace | generisch |
| 148 | Scharfer Instinkt | Buff nur auf Anwender | Rot/Brace | generisch |
| 149 | Macht der Wildnis | Buff nur auf Anwender | Rot/Brace | generisch |
| 150 | Macht des Begleiters | Begleiterbuff: benötigt die Begleiter-Ausführung. | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 152 | Giftpfeil | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | generisch |
| 153 | Treffsicherheit | Buff nur auf Anwender | Rot/Brace | generisch |
| 154 | Auge des Falken | Buff nur auf Anwender | Rot/Brace | generisch |
| 156 | Waldläufer | Buff nur auf Anwender | Rot/Brace | generisch |
| 157 | Pfeil der Vorfahren | Buff nur auf Anwender | Astralfiguren ohne Geste | zugeordnet |
| 158 | Provozieren | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 160 | Stolz des Kriegers | Buff nur auf Anwender | Rot/Brace | generisch |
| 161 | Energie der Wut | Diese Wirkung ist im Spiel noch nicht verfügbar: Ressourcengewinn durch Angriffe. | Nach Mechanik einer passenden Familie zuordnen | zugeordnet |
| 162 | Innere Kraft | Buff nur auf Anwender | Rot/Brace | generisch |
| 163 | Volles Potential | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung, Rot/Brace | generisch |
| 164 | Natürlicher Schutz | Buff nur auf Anwender | Orange/Brace | generisch |
| 165 | Aura Unterdrückung | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 166 | Alles im Fluss | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | generisch |
| 167 | Entgiftung | Angeschlossen, nativ getestet und installiert; siehe Abschlussprotokoll | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 169 | Innere Unruhe | Aktivierungswurf, Speicherung/Wiederanmeldung und magischer Skill-/Tickbonus angeschlossen | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 171 | Aktive Deckung | Buff nur auf Anwender | Orange/Brace | zugeordnet |
| 172 | Kampfinstinkt | Buff nur auf Anwender | Rot/Brace | generisch |
| 173 | Geist des Kriegers | Buff nur auf Anwender | Rot/Brace | generisch |
| 174 | Blutrausch | Buff nur auf Anwender | Rot/Brace | generisch |
| 175 | Bis in den Tot | Einmaliger Vitalität/Stärke-Tausch, Speicherung und HP-Verhalten angeschlossen | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 176 | Ewiger Sieger | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 177 | Ungebrochen | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Keine aktive Geste pauschal erforderlich | generisch |
| 178 | Geist des Feuers | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | generisch |
| 180 | Seelenplage | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 181 | Arkane Aufladung | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 183 | Gute Reflexe | Angeschlossen, nativ getestet und installiert; Gute-Reflexe-Rabatt 0,20 | Nach Mechanik einer passenden Familie zuordnen | zugeordnet |
| 184 | Hinterhältiger Pfeil | Projektil, Markierung, tatsächliche Schadenssammlung, einmalige Wiederholung und Todesabbruch angeschlossen | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 185 | Seelenschuss | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 186 | Seelensammler | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 187 | Hartes Training | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 188 | Dunkler Schleier | Angeschlossen und nativ geprüft; Sichtabnahme separat | Nach Mechanik einer passenden Familie zuordnen | zugeordnet |
| 189 | Herz des Verräters | Angeschlossen, nativ getestet und installiert; siehe Abschlussprotokoll | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 190 | Keine Gnade | Buff nur auf Anwender | Rot/Brace | generisch |
| 191 | Flinke Füße | Buff nur auf Anwender | Gold/Geste | generisch |
| 192 | Macht des Felsens | Buff nur auf Anwender | Orange/Brace | zugeordnet |
| 193 | Macht des Wassers | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | zugeordnet |
| 194 | Herr der Elemente | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | zugeordnet |
| 197 | Aurora-Segen | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | generisch |
| 201 | Waffentraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 202 | Verbrennen | Einzelziel-DoT ohne Initial-/Flächentreffer angeschlossen; zehn verzögerte Ticks | Mechanik und Darstellungsfamilie anschließen | generisch |
| 203 | Kanalisierung | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 204 | Katalysator Rein | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 205 | Katalysator Unrein | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 206 | Lunare Inkanation | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 207 | Himmlische Aufopferung | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 208 | Das ewige Wissen | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 209 | Verloren in der Dunkelheit | Bleibt mit der Seelenskill-Ausführung im späteren Seelenpaket | Keine aktive Geste pauschal erforderlich | generisch |
| 211 | Aurora Wellen | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 212 | Himmelsbrecher | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 213 | Strafendes Licht | Einzeltreffer und +5 % Skillbasiswert gegen Dunkel/Dämon angeschlossen | Orb-Geste; eigene Zauberdarstellung fehlt | generisch |
| 214 | Ausbrennen | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 215 | Heiliges Kreuz | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 216 | Heilige Vernichtung | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 217 | Göttliche Nova | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 218 | Licht kristallenes Gefängnis | Root und eingehende Lichtverwundbarkeit 1/2/3 % angeschlossen; Bossinteraktion separat | Orb-Geste; eigene Zauberdarstellung fehlt | generisch |
| 219 | Manaexplosion | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 220 | Bannmagie | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | generisch |
| 221 | Windschlitzer | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | generisch |
| 222 | Vergessener Zauber | Angeschlossen, nativ getestet und installiert; gemeinsame PvE-/PvP-Skillregeln | Keine aktive Geste pauschal erforderlich | generisch |
| 223 | Geschwindigkeit der Dox | Buff nur auf Anwender | Gold/Geste | generisch |
| 224 | Macht des Feuers | Buff nur auf Anwender | Rot/Brace | zugeordnet |
| 225 | Macht des Geistes | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | zugeordnet |
| 226 | Seelenbegleiter | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 227 | Dämonische Schockwelle | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 228 | Geheiligte Barriere | Kein aktiver Spielpfad; Werte und Lernlevel 37 definiert; Feldschutz fehlt | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 229 | Spektralketten | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 230 | Blutiger Durchbruch | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 231 | Luminus | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; eigene Zauberdarstellung fehlt | zugeordnet |
| 232 | Dunkler Impuls | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen | Orb-Geste; Kugel-Arbeitsstand | generisch |
| 233 | Kriegerischer Ansturm | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 234 | Zorn des Henkers | Einzeltreffer und +20 Kritrating je Stufe nur dieses Treffers angeschlossen | Waffenbewegung/Kontaktzeit fehlt | generisch |
| 235 | Meteoritenschauer | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 236 | Teufelspakt | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | generisch |
| 237 | Morrak´s Meister | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 238 | Attentäter | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung, Rot/Brace | zugeordnet |
| 239 | Frostschauer | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 240 | Permafrost | Angeschlossen, nativ getestet und installiert; siehe Abschlussprotokoll | Nach Mechanik einer passenden Familie zuordnen | generisch |
| 241 | Zahl der Opfer | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 242 | Assimilation | Buff nur auf Anwender | keine gemeinsame Aktivierungsdarstellung | generisch |
| 243 | Technische Perfektion | Permanente Wertespalten; Sonderwirkungen separat; Stärke und dynamischer Geschick-zu-Mana-Bonus exportiert | Keine aktive Geste pauschal erforderlich | generisch |
| 244 | Naturgeist | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 245 | Breitschwert-Training | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 246 | Wilde Bindung | Eigene Passivmechanik fehlt im Spielpfad | Keine aktive Geste pauschal erforderlich | generisch |
| 247 | Beharrlichkeit | Angeschlossen, nativ getestet und installiert; siehe Abschlussprotokoll | Keine aktive Geste pauschal erforderlich | generisch |
| 248 | Kreuzhieb | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 249 | Rudelangriff | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |
| 250 | Lebenstransfer | Kein aktiver Spielpfad; Impuls-/Kostenstaffel definiert; Begleiterheilung fehlt | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 251 | Blutender Schnitt | Angriff angeschlossen, Zusatzwirkungen einzeln prüfen; Begleitermarkierung/-bonus fehlt | Waffenbewegung/Kontaktzeit fehlt | zugeordnet |
| 252 | Streitkolbentraining | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 253 | Gunst der Sylphen | Vorhandene Windskill-Schadens-/Mana-/Cooldown-/Castzeitmodifikatoren angeschlossen | Keine aktive Geste pauschal erforderlich | generisch |
| 254 | Weisheit des Salamanders | Vorhandene Erd-/Feuerschadensboni und allgemeiner Skill-Mana-Rabatt angeschlossen | Keine aktive Geste pauschal erforderlich | generisch |
| 255 | Felszähne | Vorwärts-Rechteck angeschlossen | Bestätigte Mechanik mit vorhandener Trefferberechnung | Darstellung separat |
| 256 | Felsensalve | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 257 | Feurige Leidenschaft | Angeschlossen, nativ getestet und installiert; siehe Abschlussprotokoll | Keine aktive Geste pauschal erforderlich | generisch |
| 258 | Erdsäule | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | zugeordnet |
| 259 | Weisheit des Erdweisen | Permanente Wertespalten; Sonderwirkungen separat | Keine aktive Geste pauschal erforderlich | generisch |
| 260 | Läuterung | Angeschlossen, nativ getestet und installiert; siehe Abschlussprotokoll | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 261 | Dornige Rose | Dornige Eisranken: Zusatzinitialschaden und Namensvariante angeschlossen | Keine aktive Geste pauschal erforderlich | zugeordnet |
| 262 | Durchdringender Schuss | Physischer Projektilpfad und +20 Penetration nur dieses Treffers angeschlossen | Mechanik und Darstellungsfamilie anschließen | generisch |
| 263 | Stoßgebet | Kein aktiver Spielpfad | Mechanik und Darstellungsfamilie anschließen | generisch |

### Explizite offene Marker im aktuellen Katalog

Hier stehen die 54 Definitionen mit mindestens einem pending-Feld außerhalb späterer Lernlevel. Manche Marker beschreiben inzwischen bereits teilweise implementiertes Verhalten; sie müssen beim Anschluss gegen die oben genannten Spielpfade abgeglichen werden. Vorläufige Animationsdauern allein werden hier nicht als fehlende Zahlen gezählt.

| Nr | Skill | Offene Felder |
| ---: | --- | --- |
| 9 | Ätherregen | `effects.1.damageBasisStatus`, `effects.1.primaryTargetSelectionStatus`, `attackArea.geometryStatus` |
| 20 | Brecher des Lichts | `attackExecution.hitTimingStatus`, `effects.0.criticalImmunityStatus` |
| 24 | Doppelschuss | `attackExecution.timingStatus` |
| 31 | Elektrisches Feld | `attackArea.geometryStatus`, `attackArea.timingStatus` |
| 35 | Energieentladung | `attackArea.timingStatus`, `attackExecution.hitTimingStatus` |
| 38 | Erdbeben | `attackArea.timingStatus` |
| 46 | Ewiges Eis | `attackExecution.timingStatus`, `effects.0.actionRestrictionsStatus` |
| 47 | Explosionspfeil | `attackExecution.timingStatus` |
| 48 | Feuer der Verdammten | `attackArea.centerTracking`, `effects.0.damageBasisStatus`, `effects.1.slowLifetimeStatus` |
| 53 | Gebundener Schuss | `effects.0.actionRestrictionsStatus` |
| 56 | Geladener Nebel | `attackArea.timingStatus` |
| 63 | Kettenschuss | `tetherSettings.delayRelationToCastTimeStatus`, `tetherSettings.enemyPullSelectionStatus`, `tetherSettings.levelFourBehaviorStatus`, `tetherSettings.worldAnchorEligibilityStatus`, `tetherSettings.worldAnchorRangeStatus` |
| 65 | Klingentornado | Sechs Gesamt-Einzeltreffer verteilt, je Ziel maximal drei | Native Ausführung und bestätigte Regeln angeschlossen | Darstellung separat |
| 66 | Kopfschuss | `attackExecution.criticalImmunityStatus`, `attackExecution.timingStatus` |
| 70 | Kunai Todesstoß | `attackExecution.hitTimingStatus`, `usageRestrictions.pvpDamageFactorStatus` |
| 76 | Infernaler Kreuzschlag | `attackExecution.hitTimingStatus` |
| 84 | Lähmung | `effects.0.actionRestrictionsStatus` |
| 86 | Präzisionsschuss | `attackExecution.criticalImmunityStatus`, `attackExecution.timingStatus` |
| 88 | Salve | `attackExecution.timingStatus`, `attackArea.centerTracking`, `attackArea.timingStatus` |
| 89 | Schädelspalter | `attackExecution.hitTimingStatus`, `effects.0.actionRestrictionsStatus` |
| 95 | Schildsturm | `effects.0.actionRestrictionsStatus` |
| 97 | Schockschuss | `effects.0.actionRestrictionsStatus` |
| 99 | Schrei der Unterwelt | `attackExecution.hitTimingStatus`, `attackExecution.knockbackResistanceStatus` |
| 101 | Schwerter des Lichtes | `attackExecution.timingStatus` |
| 105 | Seelenernte | `soulHarvestSettings.damageAndHealingScalingByHitCountStatus` |
| 106 | Sprungschlag | `attackArea.timingStatus` |
| 109 | Sturm der Wut | `attackArea.timingStatus`, `attackExecution.hitTimingStatus` |
| 110 | Sturm des Feuers | `attackArea.centerTracking` |
| 111 | Sturmklinge | `attackExecution.hitTimingStatus` |
| 113 | Tödlicher Tanz | Bewegte Zielkette angeschlossen | Bestätigte Mechanik mit vorhandener Trefferberechnung | Darstellung separat |
| 115 | Überschallklinge | `attackExecution.hitTimingStatus`, `effects.0.actionRestrictionsStatus` |
| 118 | Vakuumimpuls | `effects.0.actionRestrictionsStatus`, `effects.0.airbornePullStatus` |
| 126 | Wirbelnde Klinge | Einmaliger Rundumtreffer, Radius 4 m, Variante B | Native Ausführung und bestätigte Regeln angeschlossen | Darstellung separat |
| 127 | Wutexplosion | `attackArea.timingStatus`, `attackExecution.hitTimingStatus` |
| 128 | Wutklinge | `attackExecution.hitTimingStatus` |
| 133 | Tamen | `taming.itemConsumptionStatus` |
| 180 | Seelenplage | `attackArea.geometryStatus` |
| 211 | Aurora Wellen | `waveDamageProfile.hitFrequencyStatus`, `attackArea.centerTracking` |
| 212 | Himmelsbrecher | `attackExecution.hitTimingStatus` |
| 217 | Göttliche Nova | `attackArea.centerTracking`, `visualSphereProfile.contractionTimingStatus` |
| 218 | Licht kristallenes Gefängnis | `prisonSettings.bossInteractionStatus` |
| 226 | Seelenbegleiter | `summonedCreatureSettings.currentHealthAdjustmentStatus` |
| 230 | Blutiger Durchbruch | `attackArea.timingStatus`, `attackExecution.hitTimingStatus` |
| 237 | Morrak´s Meister | `summonedCreatureSettings.threatAndAggroStatus`, `summonedCreatureSettings.currentHealthAdjustmentStatus`, `summonedCreatureSettings.rangedAttackRangeStatus` |
| 239 | Frostschauer | `attackArea.centerTracking` |
| 244 | Naturgeist | `summonedCreatureSettings.currentHealthAdjustmentStatus` |
| 246 | Wilde Bindung | `companionBondSettings.magicalPetAttackMappingStatus` |
| 248 | Kreuzhieb | `attackExecution.hitTimingStatus` |
| 249 | Rudelangriff | `packAttackSettings.preparationTimingStatus`, `packAttackSettings.magicalCompanionDamageMappingStatus` |
| 255 | Felszähne | Vorwärts-Rechteck angeschlossen | Bestätigte Mechanik mit vorhandener Trefferberechnung | Darstellung separat |
| 256 | Felsensalve | `attackExecution.hitTimingStatus`, `attackExecution.secondarySplinters.geometryStatus` |
| 258 | Erdsäule | `attackExecution.knockbackResistanceStatus`, `attackExecution.terrainPlatform.geometryStatus`, `attackArea.geometryStatus` |
| 262 | Durchdringender Schuss | `attackExecution.timingStatus` |
| 263 | Stoßgebet | `attackExecution.timingStatus` |
