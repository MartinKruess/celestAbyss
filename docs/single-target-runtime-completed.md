# Einzelzielmechaniken: Abgleich am 31. Oktober 2026

Serverseitige Ausführung meint Unreal Dedicated Server. Node validiert und
liefert aufgelöste Skillränge; Schaden, Trefferwurf und Zustandsänderungen
werden von der Unreal-Autorität ausgeführt.

Dieser Stand ersetzt pauschale alte Hinweise „Zusatzwirkungen einzeln prüfen“
im Skillbericht. Eine vorhandene Beschreibung ist eine Regelquelle, keine
Garantie, dass der entsprechende Ausführungspfad schon existiert.

## Anschließend vollständig angeschlossenes Spezialpaket

Kunai Todesstoß 70, Hinterhältiger Pfeil 184, Innere Unruhe 169 und Bis in den
Tot 175 sind inzwischen nativ ausgeführt, getestet und im Spielprojekt installiert.

- Kunai: 1,5 Sekunden ab erstem Stoß einschließlich Endpunkt, mindestens 0,5 Sekunden
  zwischen Anwendungen; Schwelle bei jedem Stoß neu prüfen. Oberhalb der Schwelle
  normaler Treffer ohne Finisherbonus/Rüstungsignorierung. Regulärer Cooldown
  ab Fensterende, auch bei unvollständiger Folge. Rüstungsignorierung lässt
  sonstige Schadensreduktionen bestehen.
- Hinterhältiger Pfeil: physisches Projektil, separater Markierungswurf nach
  tatsächlichem Treffer; anschließend nur eigenen tatsächlichen Lebensschaden
  sammeln. Initialpfeil und Wiederholungsschaden werden nicht gesammelt.
  Bei Ablauf einmal wiederholen, ohne erneuten Trefferwurf oder Mitigation.
  Tod/Abmeldung/Lebenswechsel des Anwenders und Zieltod brechen ab.
- Innere Unruhe: einmaliger inklusiver Ganzzahlwurf bei erfolgreicher Aktivierung,
  mit aktivem Buff gespeichert und bei Wiederanmeldung wiederhergestellt. Eigene
  magische Skilltreffer erhalten ihn; periodische Ticks prüfen den aktiven Buff,
  sodass sein Ablauf den Bonus für spätere Ticks beendet. Keine Autoattackboni.
- Bis in den Tot: Vitalität einmal vor dem eigenen Effekt abtasten, festen Betrag
  gegen Stärke tauschen und speichern. Wiederanmeldung zieht ihn nicht erneut ab.
  Absolute aktuelle HP bleiben erhalten, höchstens aufs Maximum begrenzt;
  Buffende stellt das Maximum ohne Heilung wieder her.

Mit dem physischen Projektilpfad sind außerdem Kopfschuss 66 und Durchdringender
Schuss 262 angeschlossen, einschließlich ihrer individuellen Krit-/Penetrationsregeln.
Zielschuss 130 ist im aktuellen Katalog unzugeordnete Reserve und gehört nicht in
unsere aktive Restliste. Seine Klassenzuordnung wurde nicht verändert.

Nachweis: Build erfolgreich, 54 gezielte JavaScript-Tests und 19 native Testgruppen
bestanden, letztere zusätzlich direkt im installierten Spielprojekt. Manifest:
`tmp/special-mechanics-installed.json`; Host-Prüfung:
`tmp/special-mechanics-host-native.log`; Prüfung im Spielprojekt:
`tmp/special-mechanics-native.log`. Persönlicher Spieltest bleibt offen.

## In diesem Anschluss ergänzt

- Blutklinge 17: 2–6,5 % tatsächlicher Lebensschaden als einmalige Selbstheilung.
  Rüstung und Reduktionen sind vorher berücksichtigt; Overkill zählt nur bis zum
  verbleibenden Leben. Verfehlen, vollständiger Block und Immunität heilen nicht.
- Lebenssauger 72: 35 HP je Stufe, auf Stufe 10 zusätzlich 2 % tatsächlicher
  Lebensschaden. Beide Anteile in einer Heilung, ausschließlich nach tatsächlichem
  Schaden; diese Trefferbedingung wurde vom Nutzer ausdrücklich bestätigt.
- Zorn des Henkers 234: +20 Kritrating je Stufe nur im aktuellen Trefferauftrag.
  Kein permanenter Bonus und kein garantierter kritischer Treffer.
- Strafendes Licht 213: Dunkel oder Dämon erhält einmalig zusätzlich 5 % des
  Skillbasiswerts. Auch bei beiden Typen nur einmal; Charakterangriff gehört
  nicht zur Bonusbasis. Es gibt keine offene Liste weiterer berechtigter Typen.
  Kreaturen können ihre Typen über `CreatureTypes` am gemeinsamen Actor angeben.
  Die vorhandenen Testmonster erhalten keine erfundenen Dunkel-/Dämon-Tags.
- Lichtgefängnis 218: vorhandenes Root plus 1/2/3 % eingehende Lichtverwundbarkeit
  für 1/2/4 Sekunden. Übernommen werden die vorhandenen Werte, keine neue
  Maximalstufenregel. Andere magische und physische Angriffe erhalten den Bonus
  nicht. Ablauf und Abhängigkeit vom Root verwenden den gemeinsamen Debuffpfad.
- Schädelspalter 89: physischer Einzelhit plus bestehende Benommenheitsausführung,
  Dauer aus dem Katalog (1/2/3 Sekunden nach Rangstaffel).
- Sturmklinge 111: ein physischer Einzelhit; zwei Dolche erzeugen keinen zweiten Hit.
- Überschallklinge 115: physischer Einzelhit plus bestehende Paralyseausführung,
  unverändert 0,5 Sekunden.

Benommenheit und Paralyse benutzen die bereits im Spiel vorhandene gemeinsame
Handlungssperre. Historische `actionRestrictionsStatus: pending`-Marker sind
keine in dieser Arbeit neu getroffene Feinregel. Besondere Bossinteraktionen
werden hier nicht erweitert.

## Bereits vorhanden und nicht erneut implementiert

Treffer/Ausweichen, Block/Durchdringung, Crit, physische/magische Rüstung,
Schadensreduktion, unterstützte Kontrollen, Wertsenkungen und feste Rest-DoTs.
Entzugspfeil 37 heilt bei erfolgreichem Treffer bereits fest um 48–156 HP,
unabhängig vom Schadens- oder Kritmultiplikator. Seine Auslassung in der ersten
Antwort war ein Berichtsfehler, keine fehlende Spielanbindung.

## Gemeinsamer Anschluss vorhandener Katalogmodifikatoren

Verbrennen 202 ist als Einzelziel-DoT angeschlossen: zehn Ticks im Abstand einer
Sekunde, erster Tick eine Sekunde nach erfolgreicher Anwendung, kein Initial-
oder Flächentreffer und kein zusätzlicher Charakterangriff. Der Zielmodus ist
in der Entwicklungsdatenbank gespeichert und zurückgelesen.

Die bereits definierten Modifikatoren von Gunst der Sylphen 253, Weisheit des
Salamanders 254 und Dornige Rose 261 werden aus dem Katalog exportiert und über
einen gemeinsamen Dedicated-Server-Auswertungspfad für Schaden, Mana, Castzeit,
Cooldown und Skillnamensvariante angewendet. Dornige Rose verändert nur den
Initialtreffer. Gruppen-/Eigenbuff-Flachboni werden nicht auf feste Rest-DoTs
übertragen. Gefrierbrands vorhandener Eisbonus und Wiederaufladung behalten ihre
bestehenden Pfade und werden nicht doppelt gezählt.

Derselbe Pfad verbindet auch den bereits definierten Mana-Rabatt von
Körperbeherrschung 67 und den permanenten physischen Skillschadensanteil von
Ungebrochen 177. Dessen letzte Kampfphase bleibt separat offen. Verloren in der Dunkelheit 209 bleibt mit seinen Seelenskills im späteren
Seelenpaket.

56 gezielte JavaScript-Tests und 20 native Testgruppen bestanden. Die nativen
Tests liefen zusätzlich direkt im installierten Spielprojekt erfolgreich.
Installation mit Sicherung und Hashprüfung: `tmp/catalog-modifiers-installed.json`.
Host-Test: `tmp/catalog-modifiers-host-native.log`; Spielprojekt-Test:
`tmp/catalog-modifiers-native.log`. Persönlicher Spieltest bleibt offen.

## Zustandsfilter, Angriffsreaktionen und Permafrost

Entgiftung 167 senkt die Chance auf neu angewendetes Gift um den vorhandenen
Rangwert (30–75 %); bestehende Vergiftungen werden weder entfernt noch erneuert.
Läuterung 260 speist die vorhandenen Gift-/Dunkelheitsreduktionen und Fluchabwehr
in eingehende Treffer und DoT-Ticks ein. Zustandskennung und Schadensschule werden
explizit übertragen; die gemeinsame DoT-Berechnung wird weiterverwendet.

Beharrlichkeit 247 reagiert auf tatsächlich erlittene kritische Treffer mit den
definierten temporären Werten, Sofortheilung und internem Cooldown. Zurückgegebener
Trefferschaden bleibt der tatsächliche Lebensverlust vor der Reaktionsheilung;
tödliche Treffer werden nicht rückgängig gemacht.
Herz des Verräters 189 gewinnt auf Rang 5 bei gleichzeitig aktivem Attentäter 238
12 Mana je eigener Autoattack-Aktion zurück, ohne zweite Zahlung für die Nebenhand.
Feurige Leidenschaft 257 prüft den definierten erfolgreichen Angriff bei weniger
als 50 % Mana einmal pro Aktion. Ihr aktiver Buff ergänzt ausschließlich
Autoattacks um den definierten festen magischen Schaden und 5 Mana bei Erfolg,
einmal pro Aktion. Der auslösende Treffer bekommt keinen rückwirkenden Bonus;
Statusanwendungen, DoT-Ticks und Wiederholschaden lösen ihn nicht aus.

Permafrost 240 ist ein persistenter Toggle mit einmaligen Aktivierungskosten,
13/21/29 Mana Verbrauch je Regenerationstakt, 2/4/6 Sekunden Eis-Cooldownrabatt
und zusätzlichem Prozentpunkt Einfrierchance im vorhandenen Eis-/Gefrierbrandpfad.
Die bestätigte Regel ist in der Entwicklungsdatenbank gespeichert:
**Minimum 1 Sekunde, nur neue Cooldowns**. Laufende Fristen bleiben unverändert.
Verbrauch läuft auch bei vollen Ressourcen; zu wenig Mana beendet den Toggle ohne
Teilabbuchung. Ausschalten ist ohne Mana möglich; Wiederbeitritt kostet keine
erneuten Aktivierungskosten.

44 gezielte JavaScript-Tests und 21 native Testgruppen bestanden. Alle 21 Gruppen
bestanden zusätzlich im installierten Spielprojekt. 52 installierte Dateien wurden
per Hash verglichen, ohne Abweichung. Alle Felder und IDs der 261 Katalogeinträge
wurden lesend gegen die Entwicklungsdatenbank bestätigt.
Nachweise: `tmp/defined-combat-js.log`, `tmp/defined-combat-host-native.log`,
`tmp/defined-combat-native.log`, `tmp/defined-combat-installed.json`.
Persönlicher Spieltest bleibt offen. Der zusätzlich gestartete Gesamtlauf war
nicht grün (603/694 Tests im damaligen Stand); ältere Katalogerwartungen und
Integrationstests sind dadurch nicht als abgenommen zu verstehen.

## Abschluss der verbleibenden PvE-Anschlüsse

**Energieausbruch 34:** Die bestehende 10/12/15-%-Kapazität absorbiert physischen
und magischen Schaden nach der normalen Schadensberechnung. Überlauf trifft das Leben.
Der 10-%-Autoattackbonus gilt für die normalen Treffer; Skills erhalten ihn nicht.
Je Mana-Regenerationstakt werden 1 % Max-Mana verbraucht. Bei Manamangel enden Bonus
und Verbrauch, der restliche Schild bleibt; Mana-Erholung startet den beendeten Support
nicht erneut. Schildbruch und Ablauf beenden die gebundenen Wirkungen. Restkapazität
und Supportzustand sind in Charaktermodell, Save-Vertrag und Wiederherstellung enthalten.
Die bestätigten 15 Sekunden beziehungsweise 20 Sekunden auf Maximalrang bleiben erhalten.

**Ungebrochen 177:** Der erste tödliche Schaden startet bei bereitem internem Cooldown
20–30 Sekunden letzte Kampfphase und stellt 80 % Max-Leben wieder her. Lauf-/Angriffstempo
kommen aus den vorhandenen Rangwerten. Heilung ist erlaubt, weitere tödliche Treffer
führen zum normalen Tod, und Ablauf erzwingt diesen unabhängig von zwischenzeitlicher
Heilung. Es gibt keine Unverwundbarkeit. Phase und Cooldown werden gespeichert, ohne
beim Wiederanmelden erneut zu heilen. Speichern direkt beim Ablauf kann den Tod nicht
umgehen. Der bereits vorhandene permanente Skillschadensbonus wird nicht doppelt addiert.

**Vergessener Zauber 222:** Im Skillfenster kann ein anderer erlernter Skill ausgewählt
werden. Der Dedicated validiert die Auswahl und speichert sie mit dem Charakter.
Für jeden der 31 anderen Druiden-Skills wird serverseitig eine zusätzliche numerische
Variante aus den bestehenden Progressionsregeln erzeugt. Ausführungs-/Passiv-/Tooltipwerte
werden eine effektive Stufe höher ausgewertet, auch über das Lernmaximum hinaus.
Gekaufte Ränge, Punktkosten und Voraussetzungen werden nicht erhöht. Wechseln entfernt
den Bonus vom vorherigen Skill; wiederholtes Auffrischen und Wiederanmelden stapeln ihn
nicht. Die bereits vorhandenen sechs Attributkosten bleiben einmalig an den gelernten
Quellskill gebunden. Noch separat zurückgestellte Zielskills erhalten dadurch keinen
vorzeitig erfundenen Ausführungspfad.

**Aggro und Provokation:** Gegner sammeln tatsächlichen verursachten Lebensschaden
je Angreifer, gewichtet mit Provozieren beziehungsweise Aura Unterdrückung. Feste
500 Aggro der beiden Brecher werden bei erfolgreicher Ausführung nach Kostenabbuchung
unabhängig von Treffer/Block und ohne Multiplikator hinzugefügt. Tote, abgemeldete oder
einem neuen Lebenszyklus zugehörige Angreifer verlieren ihren Eintrag. Monster-KI nutzt
das höchste gültige Aggroziel; Rückkehr, Tod und Wiedererscheinen leeren die Einträge.
Schildstoß ergänzt auf Rang 20 bei erfolgreichem Treffer zwei Sekunden Provokation.
Diese hat vorübergehend Vorrang vor dem Aggrostand und erlaubt nur normale Angriffe auf
den Anwender; anschließend gilt wieder die Aggroreihenfolge. Provozieren ist ein
persistenter Toggle, mit 25/45 Mana je Regenerationstakt und klassenrichtigem Ranglimit.
Ausschalten ist auch während seiner Abklingzeit möglich; erneutes Einschalten beachtet sie.

Gemeinsame PvE-/PvP-Regel (ausdrücklich bestätigt): Jeder Skill übernimmt zunächst
unverändert dieselben Werte, Berechnungen und Wirkungen. Konkrete PvP-Abweichungen
werden erst nach ausdrücklicher Entscheidung ergänzt. Der jetzige Umfang bleibt PvE;
PvP-Infrastruktur gehört in ein späteres Systempaket. Schildstoß wird nicht als
zusätzlich offener Skillanschluss geführt.

**Prüfung und Installation:** 49 gezielte JavaScript-Tests und 23 separate Backend-
Speicher-/HTTP-Vertragstests bestanden. 23 native Testgruppen bestanden im Host und
nochmals direkt im installierten Spielprojekt, einschließlich Monster-KI. 66 installierte
Dateien wurden per Hash geprüft. Der gesamte exportierte Katalog mit 261 Definitionen
stimmt feld- und ID-genau mit der Entwicklungsdatenbank überein; vorhandene Skillregeln
wurden nicht neu erfunden oder unnötig umgeschrieben. Neue Charakterzustände werden über
das erweiterte Datenbankschema gespeichert. Persönliche Charakter-/Gameplayabnahme bleibt offen.

Nachweise: `tmp/remaining-mechanics-js.log`, `tmp/remaining-mechanics-http.log`,
`tmp/remaining-mechanics-build.log`, `tmp/remaining-mechanics-host-native.log`,
`tmp/remaining-mechanics-native.log`, `tmp/remaining-mechanics-installed.json`.
Die bekannte ältere Gesamtsuite ist damit nicht pauschal grün; insbesondere zwei
ältere Erwartungen in `skillProgression.test.js` widersprechen weiterhin dem aktuellen
Katalog. Die neue Zusatzrang-Ausführung hat eigene erfolgreiche Prüfungen.

## Gute Reflexe und Dash

Nutzerentscheidung: Der vorherige Rabatt 0,02 wird ausdrücklich durch **0,20**
normalisierte Ausdauer ersetzt. Datenbankänderung mit Sicherung, Schema-Validierung,
Rücklesen und Katalogexport; keine Änderung der bisherigen Dash-Rangkurven.
Gute Reflexe 183 ist als normaler Eigenbuff angeschlossen: 1–10 Agilität,
600 Sekunden, 60 Sekunden Cooldown, 0,1 Sekunden Castzeit und bisherige Manakosten.
Der Rabatt ist auf jeder Buffstufe gleich, gilt ausschließlich für Dash und endet
mit dem Buff. Er wird beim Wiederanmelden zusammen mit dem vorhandenen Buffzustand
wiederhergestellt und stapelt sich nicht. Sprünge behalten ihre bisherigen Kosten.

Dash 21 hatte zuvor keinen nativen Ausführungspfad. Er ist nun über die normale
Hotbar nutzbar und verwendet seine bestehenden Katalogwerte: 1–2 Meter, 1–0,5 Sekunden,
6–3 Sekunden Cooldown und 0,50–0,20 Grund-Ausdauerkosten. Der Rabatt wird vor dem
Abbuchen serverseitig angewendet und auf mindestens null begrenzt. Mit Gute Reflexe
kostet Dash auf Rang 1 noch 0,30 und auf Rang 10 null Ausdauer, auch bei leerer Leiste.
Dash verbraucht kein Mana. Der Tooltip zeigt zusätzlich die aktuellen Ausdauerkosten.

Die Bewegung verwendet CharacterMovement-Root-Motion und die bestehende Kapsel-/
Bodenprüfung des Ansturms. Richtung ist die aktuelle horizontale Bewegungsrichtung,
bei Stillstand die Blickrichtung. Es gibt keinen Sofort-Teleport. Hindernisse,
fehlender sicherer Boden, Luftzustand oder Festhalten verhindern den Start ohne
Kostenabbuchung. Festhalten und Tod beenden die Bewegung. Der eigene Anwendungs-
Cooldown und die Sperre gegen doppelte Starts laufen serverseitig.
Keine neuen Animationsassets; sichtbare Animation/Feinabstimmung bleibt separat.

Kriegerischer Ansturm 233: Schildsturm als Referenz, ein Meter Rückstoß vom Anwender
weg und keine Bossverschiebung sind ebenfalls mit Sicherung in der Datenbank
festgehalten. Seine native Ausführung wurde in diesem auf Eigenbuff/Dash begrenzten
Schritt nicht ergänzt; sie bleibt im angekündigten Bewegungsdurchgang.

Prüfung: 52 gezielte JavaScript-Tests und 24 native Testgruppen erfolgreich.
Im nativen Bewegungstest wurden 200,04 cm mit dem Root-Motion-Pfad zurückgelegt;
Rabatt, Kostenminimum, normale Abbuchung, unveränderte Sprungkosten, Wiederbeitritt,
Hindernisse, Luftzustand, Cooldown und Abbruch durch Festhalten sind abgedeckt.
Native Wiederholung im installierten Spielprojekt und Hashvergleich sind im
Installationsnachweis dokumentiert. Persönliche visuelle Spielabnahme bleibt offen.
Nachweise: `tmp/good-reflexes-dash-js.log`, `tmp/good-reflexes-dash-host-native.log`,
`tmp/good-reflexes-dash-native.log`, `tmp/good-reflexes-dash-installed.json`.
Entscheidung: `data/balancing/good-reflexes-dash-decision.json`.

## Dunkler Schleier und Schattenangriffe

Die Präzisierung ist mit Sicherung und Rücklesen in der Entwicklungsdatenbank
hinterlegt. Nach der Castzeit von 0,1 Sekunden folgen 0,5 Sekunden Vorbereitung.
Für andere verschwindet das Modell kurz und blinkt wieder auf; mechanisch bleibt
es bis zum Ende der Vorbereitung erkennbar und angreifbar. Erst danach laufen
volle 5 beziehungsweise 8 Sekunden Tarnung. Der Anwender sieht sich immer selbst.
Die Modell-/Anhangsichtbarkeit wird pro Betrachter gesteuert; öffentliche replizierte
Tarnungs-Zeitstempel erlauben Gegneransichten ohne Zugriff auf private Bufflisten.
Kollision und Schadensempfang bleiben bestehen. Gruppen und Begleiter sind später.

Bei vollständiger Tarnung werden eigene NPC-Aggrowerte gelöscht, andere bleiben
unverändert. Monster wählen ein anderes gültiges Aggroziel oder kehren zurück.
Direkte Zielwahl und erneute Erkennung durch Nähe ignorieren getarnte Spieler.
Zufalls-, Flächen- und periodische Treffer sowie erfolgreich angewendete negative
Zustände bleiben möglich und beenden Tarnung, Anlauf oder ausstehende Rückkehr.
Verfehlte Treffer decken nicht auf. Aufdecken entfernt keine laufenden Cooldowns.
Normale eigene Angriffe decken bereits bei ihrer tatsächlichen Ausführung auf,
auch wenn der anschließende Treffer verfehlt oder geblockt wird; bloßer Tastendruck
und abgebrochene Casts gelten noch nicht als ausgeführter Angriff.

Schattenschlag 92 erfordert vollständige Tarnung und verwendet den vorhandenen
physischen Einzeltreffer. Nach Ausführung ist der Anwender eine Sekunde sichtbar.
Die ursprüngliche Endzeit bleibt unverändert. Bei zwischenzeitlichem Treffer,
anderem eigenen Angriff oder abgelaufener Originaldauer gibt es keine Rückkehr.
Schattenschlag ist die einzige Angriffs-Ausnahme; die alte Schattenfallen-Ausnahme
ist aus Regelwert und Text entfernt. Diese Entscheidung schließt keine neue
Fallen-Ausführung außerhalb dieses Pakets ein.

Schattendolch 90 erfordert Tarnung beim Start und erneut nach seiner Castzeit.
Bis zum Bewegungsstart bleibt der Anwender getarnt; dann endet die Tarnung dauerhaft.
Die vorhandene sichere Boden-/Kapselprüfung und CharacterMovement-Root-Motion werden
für höchstens drei Meter Zieloberflächenabstand verwendet. Die bisherigen vorläufigen
0,5–0,7 Sekunden Bewegungsdauer bleiben erhalten. Kein Schaden vor dem Einschlag:
Nach der Bewegung werden Ziel, Reichweite, Lebenszyklus und Kosten erneut geprüft,
und höchstens ein physischer Treffer wird ausgeführt. Festhalten, Tod und ungültiger
Lebenszyklus brechen ab. Keine neuen Animationsassets und keine visuelle Abnahme.

55 gezielte JavaScript-Tests und 25 native Gruppen bestanden. Die neue Gruppe prüft
Anlauf und Aufblinken, unveränderte Fremdaggro, verlorenen Monsterfokus, ausbleibende
Wiedererkennung, Selbst-/Fremdsichtbarkeit, Wiederbeitritt, temporäre Aufdeckung,
Abbruch durch Treffer und eigene Angriffe, normalen Cooldown sowie den echten
Pulse-Aufruf der vorhandenen Schadensfläche. Für deren echte Überlappungsereignisse
ist die Testwelt vollständig initialisiert. Schattendolch wird mit realer Bewegung,
Aufdeckung beim Losstürmen, spätem Einzeltreffer und Drei-Meter-Grenze geprüft.
Alle 25 Gruppen bestanden zusätzlich direkt im installierten Spielprojekt.
71 installierte Dateien sind ohne Hashabweichung geprüft; der Katalog mit 261
Definitionen stimmt feld- und ID-genau mit der Entwicklungsdatenbank überein.

Nachweise: `data/balancing/dark-veil-execution-decision.json`,
`tmp/stealth-js.log`, `tmp/stealth-host-native.log`, `tmp/stealth-native.log`,
`tmp/stealth-installed.json`. Persönliche Spiel-/Sichtabnahme bleibt offen.


## Gebundener Schuss 53 – 31. Oktober 2026

Bestätigt und in der Entwicklungsdatenbank gespeichert: Schuss → Vorwärtsrolle
zwei Meter nach rechts aus Figurensicht → zweiter Schuss. Halber Gesamtschaden
pro Pfeil einschließlich Charakterangriff; vorhandene Fesselung erst bei zwei
Schadentreffern auf dasselbe Ziel. Jeder Pfeil durchläuft die bestehende Treffer-,
Block-, Crit-, Rüstungs- und Schadensberechnung. Ein gemeinsamer Zustand pro
Anwendung verhindert Verwechslungen zwischen Anwendungen, Spielern und Leben.
Mana und Cooldown einmal beim ersten Schuss; Abbruch danach erstattet nichts.
Kein zweiter Schuss bei Tod, Kontrolle, ungültigem Ziel oder abgebrochener Rolle.

Die bestehende Castzeit 0,4 Sekunden ist die Vorbereitung vor dem ersten Schuss;
die Rolle folgt mit 142/60 Sekunden im natürlichen Tempo der vorhandenen Vorlage.
Die Zwei-Meter-Bahn nutzt die gemeinsamen Kapsel-/Bodenprüfungen. Keine Immunität.
`A_BoundShot_Roll_InPlace` ist eine getrennte Kopie von Stand To Roll, bei der nur
Root-X/Y konstant gehalten wird. Alle lokalen Knochenposen, Root-Höhe, Rotationen
und Clipdauer sind über sämtliche 143 Samples technisch geprüft erhalten.
Originalclips bleiben unverändert; Waffenhaltung und finale Übergänge sind noch
keine gestalterisch freigegebene Charakteranimation.

Nachweise: `tmp/bound-shot-js.log` (33 Tests),
`tmp/bound-shot-additional-js.log` (11 Tests),
`tmp/bound-shot-native.log` (26 native Gruppen). Der neue native Test nutzt die
Toolbar, die tatsächliche Root-Motion-Bewegung, echte Pfeilkollisionen und das
bestehende Root-System. Er prüft außerdem einmalige Kosten, keine vorzeitige
Ausführung, keinen Root bei nur einem/dupliziertem Treffer, Verfehlen/Block,
Lebenwechsel und Abbruch nach dem ersten Schuss.

Installation: `unreal/InstallBoundShot.ps1` sichert vorhandene Dateien und prüft
alle 74 installierten Dateien per SHA-256. Manifest `tmp/bound-shot-installed.json`.
Mehransicht-Screenshots: `tmp/bound-shot-roll-frames/` (Front/Seite/Draufsicht).
Ein bestehender Schattendolch-Zeittest setzt nun in seiner Test-Fikstur garantierte
Treffer, damit zufälliges Verfehlen keine Bewegungsprüfung scheitern lässt;
die Trefferchance im Spiel wurde dafür nicht verändert.


## Erste physische Nahkampfflächen – 1. November 2026

Abräumer 3, Energieentladung 35, Rotier Schlag 87 und Schockwelle der Regeneration
98 verwenden jetzt eine gemeinsame serverautoritative Flächenausführung.
Bestätigte Maße und Zielregeln stehen in `docs/physical-melee-areas.md` und
`data/balancing/physical-melee-area-decision.json`; alle vier Definitionen sind
in Mongo gespeichert, exportiert und mit stabilen IDs zurückgeprüft.

49 ausgewählte JavaScript-Tests und 27 native Host-Testgruppen bestanden.
`Celest.Skills.PhysicalArea` prüft echte Toolbar-Aktivierung ohne gewähltes Ziel,
mehrere Schadensempfänger, Ein-/Austreten vor Einschlag, Körper-/Wandverhalten,
Kosten einmal pro Anwendung, Abbruch, fehlende Ressourcen, leere Flächen,
gemeinsame Effekte/Heilung, beide Rundumradien, Trapezrichtung und die drei
nächsten Ziele. Der kombinierte Lebenskosten-/Opfergabeabzug wird atomar geprüft.
Keine Animationsassets verändert. Logs: `tmp/physical-area-js.log`,
`tmp/physical-area-host-native.log`, `tmp/physical-area-native.log`.

Installation ins lokale Spielprojekt abgeschlossen: alle 27 nativen Gruppen auch
dort grün. Manifest `tmp/physical-area-installed.json`, 78 Dateien ohne Hash-
Abweichungen; vorheriger Stand unter Saved/PhysicalAreaBackup gesichert.


## Erdbrecher, Beben und Schmetterschlag – 1. November 2026

Bestätigte Geometrien und Ausführung in DB gespeichert und zurückgelesen:
Erdbrecher 39, Kreis mit 5 m Durchmesser, bis fünf nächste Gegner, etwa 1 m
Rückstoß; Beben 15, Kreis mit 3 m Durchmesser und bestehender Verlangsamung;
Schmetterschlag 96, drei Stränge 4 m × 0,5 m bei 0°/±25°, drei nächste Gegner
je Strang. Bei Überlappung erhält ein Gegner ausdrücklich je Strang einen
vollen Treffer. Kosten/CD bleiben einmalig; der frühere Einzelzielpfad für 96
ist in beiden Klassen durch die gemeinsame Flächenausführung ersetzt.

Gemeinsamer Rückstoß wird auf dem Dedicated Server über einen Timer ausgeführt
und repliziert. Kollisionssweep und Bodenprüfung begrenzen die Verschiebung;
KI pausiert währenddessen ihre eigene Bewegung. Bossstatus sperrt jeden Aufruf,
auch bei späteren Skills. Keine neuen Animationen. Die strukturierten übrigen
Rückstoßdefinitionen 233/258 speichern ebenfalls Bossimmunität; deren separate
Bewegungs-/Terrainmechaniken bleiben dadurch nicht vorzeitig abgeschlossen.

53 JavaScript-Tests und alle 28 nativen Host-Gruppen grün. Der neue native Test
prüft echte Mehrzieltreffer, Zielbegrenzung, einen Meter tatsächlichen Rückstoß,
Boss-Schaden ohne Verschiebung, Wandkontakt, fehlenden Boden, Beben-Verlangsamung,
alle drei Stränge, dreifachen Überlappungsschaden und Ausschluss des vierten
Gegners je Strang. Logs: `tmp/extended-physical-area-js.log`,
`tmp/extended-physical-area-host-native.log`, `tmp/physical-area-native.log`.

Auch alle 28 nativen Gruppen im installierten Spielprojekt bestanden. 80 Dateien
per SHA-256 verifiziert, keine Abweichung. Backup und Installationsmanifest:
`tmp/physical-area-installed.json`. Alle 261 Katalogdefinitionen und IDs gegen
Mongo geprüft. Für die drei neu bestätigten Flächen ist kein Regelpunkt offen.


## Felszähne 255 und Tödlicher Tanz 113 – 1. November 2026

Felszähne: bestätigte Vorwärtsfläche 4 × 5 m, ein Initialtreffer je Gegner,
Anwender als Ursprung und Blickrichtung als Orientierung. Kein Zielzentrum,
keine zusätzlichen Treffer durch die drei/vier später sichtbaren Zähne.

Tödlicher Tanz nutzt die gespeicherten Rangwerte, 3–8 Einzeltreffer, bewegten
Suchradius von 3,5 m und die bereits vereinbarte Verteilung. Aktuell erreichbare
Ziele mit den wenigsten bisherigen Versuchen werden bevorzugt; noch unbesuchte
kommen vor Wiederholungen. Ein einzelner Gegner/Boss erhält alle Treffer, und
die Figur endet gegenüber der ursprünglichen Startseite. Die Bewegung verwendet
die bestehende replizierte Root-Motion-Ausführung mit kollisions-/bodengeprüften
Wegpunkten und Umwegen; keine Teleports durch Wände oder Gegnerkörper. Der frühere
Schildpfad-Check wurde ohne Regeländerung um eine Prüfung beliebiger Startpunkte
erweitert. Kosten, Opfergabe und Cooldown einmal beim ersten gültigen Wegstart.
Tarnung folgt den vorhandenen eigenen Angriffsregeln; kein neuer Sonderfall.

0,3 Sekunden bleiben ausdrücklich vorläufiges nominales Tempo, geteilt durch die
Trefferzahl. Wegpunkte und Serverframes können die tatsächliche Folge verlängern.
Animationen sind nicht neu erstellt/freigegeben. Felszähne-Zahnzahl bleibt optisch.

55 JavaScript-Tests und 29 native Host-Gruppen bestanden. Der neue Test benutzt
die Toolbar, tatsächliche CharacterMovement-Root-Motion und bestehende
Schadensberechnung. Nachgewiesen: ein Rechtecktreffer und seine Grenzen,
alle acht Boss-Treffer samt gegenüberliegender Endposition, drei Treffer auf zwei
Gegner 2:1 mit neu erreichtem Ziel außerhalb des ursprünglichen Suchbereichs,
einmalige Kosten, Unterbrechung, Lebenwechsel, Zielverlust und Ablehnung unsicherer
Wege vor Zahlung. Logs: `tmp/dance-rock-js.log`, `tmp/dance-rock-host-native.log`.

Zusatzprüfung große Bosse: auch ein achtfach skalierter Kollisionskörper erhält
alle acht vollen Treffer, mit korrekter gegenüberliegender Endposition. Der
Umrundungsradius berücksichtigt die geraden Wegpunktsegmente; danach geht die
Figur bis auf normalen Nahkampfabstand an die Zieloberfläche heran. Bereits
nahe Ziele benötigen keine wiederholte Annäherungsbewegung. 29 Host-Gruppen
auch mit diesem Größenfall grün.

Abschluss: Auch alle 29 Gruppen im installierten Spielprojekt grün, einschließlich
des großen Bosses. 83 installierte Dateien ohne SHA-256-Abweichung; Manifest und
Backupnachweis `tmp/dance-rock-installed.json`. DB-Abgleich: alle 261 Definitionen
und IDs identisch. Optische Zahnzahl und Tanzanimation bleiben separat.


## Klingentornado 65 und Wirbelnde Klinge 126 – 1. November 2026

Explizit bestätigte und gespeicherte Zuordnung: Wirbelnde Klinge Variante B,
ein Initialtreffer auf alle Gegner im Radius 4 m, keine Bewegung und keine alte
Fünferfolge. Klingentornado hat **sechs Trefferplätze insgesamt**, maximal sechs
verschiedene Gegner in Radius 5 m und maximal drei Versuche je Gegner. Aktuell
ungeprüfte/unbesuchte gültige Ziele kommen vor Wiederholungen; nachträglich
in den Bereich eintretende Gegner können noch offene Plätze erhalten.
Keine Flächenwelle mit sechs Treffern je Empfänger. Geprüfte Verteilungen:
1 Gegner → 3, 2 → 3/3, 3 → 2/2/2, 4 → 2/2/1/1, 5 → 2/1/1/1/1, 6 → je 1.

Bestätigtes Tempo: clamp(4 / effektives Angriffstempo, 1, 4), bei Folgenstart
ermittelt, sechs gleichmäßige Slots einschließlich Anfang/Ende. Abbruch stoppt
verbleibende Slots, Kosten/CD einmal. Vorhandene Mana-Kurven bleiben ausdrücklich
unverändert. Der alte von vier Treffern abgeleitete OutputCost bei Klingentornado
wurde durch die bestehende lineare Kostenkurve ersetzt, damit die neue Trefferzahl
keine unbeauftragte Mana-Erhöhung bewirkt. Bestehende physische Trefferberechnung
ist über einen gemeinsamen Hilfsaufruf für Pulse und Einzeltrefferslots angebunden.

57 JavaScript-Tests und 30 native Host-Gruppen bestanden. Der native Test zählt
tatsächlichen Schaden bei null bis sieben Gegnern einschließlich Einzelboss,
prüft Eintritt während der Folge, Angriffstempo und Begrenzungen, einmalige
Zahlung, Abbruch/Lebenwechsel und den einmaligen Rundumtreffer von Variante B.
Nachweise: `tmp/rogue-area-js.log`, `tmp/rogue-area-host-native.log`.

Abschluss: Auch alle 30 nativen Gruppen im installierten Spielprojekt grün.
86 Dateien per SHA-256 ohne Abweichung geprüft. Backup/Manifest:
`tmp/rogue-area-installed.json`. Alle 261 Definitionen und IDs DB-identisch.

2026-11-01: Ladehänger beim tatsächlichen Dedicated-Beitritt behoben. Serverinterne
ProjectileRank-Ausführungsfelder von der Clientreplikation ausgeschlossen;
Reflection-Regression sichert die elf erforderlichen Clientfelder. Alle 30 nativen
Gruppen grün, neu installiert, Schurki mit HUD und Toolbar im Testlevel sichtbar.
Details und Live-Nachweis: `local-unreal-start.md`.


2026-11-01, klassenübergreifender Nachtrag: Tank-Ladehänger ebenfalls durch ein
übergroßes PlayerState-Paket verursacht (75.010 Byte). Buff-Ausführungsdaten und
rein serverseitige passive Katalogfelder von Replikation ausgeschlossen; benötigte
Clientdaten für Tooltips und Eingabe erhalten. Alle 13 vollständigen Klassenkataloge
per FRepLayout gemessen: 32.320–43.167 Byte, Knight 37.666 Byte, Budget unter
48.000 Byte. 31 native Gruppen und 19 gezielte JS-Tests grün, alle 261 Definitionen
DB-identisch. 89 installierte Dateien per Hash bestätigt.

Echter normaler Login und Dedicated-Beitritt für Herby, Lumi, Heili, Schurki,
Jürgen und Tanky erfolgreich, jeweils mit Charakter, Werten und vollständigem
Skillkatalog. Getrennte PIE-Sitzungen; der Menüwechsel wurde vom Python-Testhelfer
nicht zuverlässig ausgelöst und gilt ausdrücklich nicht als geprüft. Im frischen
Dedicated-Log keine Meldung über übergroße Bunches.

Dunkler Schleier deaktiviert beim Castbeginn einen zuvor laufenden Autoangriff
samt ausstehendem Nahkampfschlag, damit dieser nicht ungewollt die Tarnung bricht.
Native Regression prüft diesen Fall sowie Monstererkennung, Fokusverlust und
Wiedererkennung. Der konkrete gemeldete Sichttest beim Monster bleibt erneut
im Spiel zu prüfen; die genaue damalige Abbruchursache ist nicht protokolliert.
ChangeHealth meldet tatsächlich erhaltene Heilung als getrennte grüne +Zahl,
begrenzt auf den effektiven Lebensgewinn. Visuelle Sichtprüfung noch offen.
Nachweis: `tmp/all-classes-fix-proof.json`, `tmp/all-classes-live-entries.log`.

2026-11-01 Nutzerprüfung: Wirbelnde Klinge 126 und Klingentornado 65 verursachen
im laufenden Schurken-Test Schaden an mehreren Gegnern; beide AOEs damit auch
im Spiel bestätigt. Player-Tooltips in services/skillTooltip.js unterscheiden nun
den gleichzeitigen Rundumtreffer von der verteilten Sechserfolge. Definierte
Flächen erhalten die Kategorie „Flächenangriff (AOE)“. Sieben Tooltiptests grün.
Die Katalogbeschreibungen in MongoDB waren bereits unterschiedlich und korrekt;
der generische kurze Präsentationstext war die Ursache der gleichen Anzeige.
Die neuen Präsentationstexte benötigen einen Backend-Neustart und neuen Beitritt;
während der laufenden Nutzerprüfung noch nicht neu gestartet.

Dunkler Schleier: Nutzer bestätigt Schutz vor Angriffen während der Laufzeit,
beobachtet aber weiterlaufende Verfolgung. Dieser Fehler ist offen. Bestehender
Code enthält Fokusentfernung und Rückkehr zur Ausgangsposition; deshalb zunächst
Verfolgung bei Richtungswechseln von einer Rückkehrbewegung unterscheiden.
Keine weitere Änderung der Tarnungsregeln oder behauptete Behebung ohne Nachweis.


2026-11-01 AOE-Gesamtaudit: 261 Definitionen geprüft; 36 bestätigte Schadens-
Flächen-/Mehrzielskills, davon 12 angebunden und 24 noch nicht vollständig
angebunden. Sieben Unterstützungsfelder separat; fünf weitere Namen/Explosionen
sind keine bestätigten zusätzlichen AOEs. Vollständige Liste und Anbindungsstand:
`open-area-skills.md`, maschinenlesbar `../data/reports/area-skill-audit.json`.
Erlösendes Feld 40: 12 m Radius, physischer Initialtreffer und 5000 zusätzliche
Aggro pro betroffenem Gegner bereits definiert, keine neue Grundregel nötig.
Präsentation erfasst nun bestätigte Flächen auch ohne definierte Geometriemarkierung
und unterscheidet unterstützende Flächen von Flächenschaden. Falsche/generische
Kurztexte der betroffenen AOEs korrigiert. Sieben Tooltiptests grün; neue Texte
mit nativer Replikationsserialisierung aller 13 Klassen geprüft, Maximum 43.685 Byte
unter 48.000-Byte-Budget. Kein zusätzlicher replizierter Ausführungswert. Laufender
Backendprozess während Nutzerprüfung nicht neu gestartet, Anzeigewechsel deshalb
noch ausstehend. Keine Schadensmechaniken oder MongoDB-Definitionen geändert.
Dunkler Schleier wird auf Nutzerwunsch bis zur späteren Spezialskillprüfung
zurückgestellt; Nähe-/Verfolgungsproblem bleibt ausdrücklich offen.


## Erdbeben 38 angeschlossen – 2026-11-01

Bestehende Definition unverändert übernommen: Schamane und Butcher, Kreis um den
Anwender mit 5 m Radius, ein Treffer pro gültigem Gegner, keine Zielbegrenzung.
P-Grundschaden 167 +53/Rang und M-Grundschaden 35 +25/Rang, jeweils einmal plus
passendem aktuellem Charakterangriff. Gemeinsame Treffer-/Crit-/Block-/Abwehrpipeline;
passende Schadensmodifikatoren getrennt je Kanal. Slow 7–16 % für 3 Sekunden nach
Treffer, Mana 51 +20/Rang einmalig, 0,1 s Cast und 55 s Cooldown. Kein Rückstoß.
MagicalBaseDamage bleibt ausdrücklich NotReplicated; kein neuer Client-Payload.
Datenbankmarker definiert, Backup vor Update; alle 261 IDs und Felder DB-identisch.

Build und 31 native Gruppen grün, 27 gezielte JS-Tests grün. Der native Test führt
den echten Rundumcast für beide Klassen aus und prüft beide Schadenskanäle gegen
Abwehr, Vorder-/Rückseite, Außenbereich, Slow, einmalige Zahlung und Doppelabschluss.
Alle 13 Klassenkataloge unter 48.000 Byte. 89 installierte Dateien hashidentisch.
Backend, Dedicated und Editor neu gestartet; Schurki normal beigetreten und im
Testlevel mit Werten und Toolbar sichtbar. Persönliche Sichtprüfung von Erdbeben
am betreffenden Charakter bleibt offen. Die AOE-Labels und korrigierten Kurztexte
sind beim Backend-Neustart ebenfalls ausgeliefert. Offene AOE-Liste: 23 statt 24.
Nachweise: `tmp/earthquake-proof.json`, `tmp/earthquake-build.log`,
`tmp/earthquake-native-tests.log`, `tmp/earthquake-install.log`.


## Blutiger Durchbruch 230 – Zweiphasenfolge installiert (2026-11-01)

Neue bestätigte Folge ersetzt Axtwurf und dreiphasigen Rundumabschluss: zuerst
höchstens ein Gegner bis 2 m vorne mit einem Drittel P-Skill-Grundschaden; dann
2 m geradeaus durch Kreaturenkörper, Blickrichtung bleibt; danach die drei
nächsten weiteren Gegner im vorderen Halbkreis (180 Grad, Radius 2 m) um die
neue Position mit je zwei Dritteln Grundschaden. Das erste Ziel wird nicht erneut
getroffen. Je Treffer voller aktueller P-Angriff, maximal vier verschiedene Ziele.
Grundschadenskurve 540–5400, Mana 216–2160, Cast 0,4 s und CD 90–81 s erhalten.

Der gespeicherte Abstand von einer Sekunde zwischen den ersten beiden alten
Phasen ist vorläufig die Bewegungsdauer; keine neue freigegebene Animation.
Root Motion benutzt den vorhandenen Dashweg. Weltkollision und tragfähiger Boden
werden geprüft; der Endpunkt muss frei sein. Nur Kreaturen werden während der
Passage ignoriert; bestehende Ignore-Einträge bleiben erhalten. Nach Abschluss,
Abbruch oder Lebenwechsel wird die temporäre Ausnahme entfernt. Zahlung/CD einmal
beim ersten Hieb, Doppelaufrufe erzeugen keine weiteren Treffer oder Zahlungen.
Folgeziele werden erst am Ende der tatsächlichen Bewegung erfasst.

32 native Gruppen und 28 gezielte JS-Tests grün. Neuer nativer Test führt echte
Root Motion durch das erste Monster aus (gemessene X-Verschiebung 200,02 cm),
prüft Drittel-/Zweidrittelschaden, Front-/Rückseite, nächste drei, Ausschluss des
ersten Ziels, Reichweite, Weltwand, leere Anfangsfläche, Kosten, Abbruch und
Lebenwechsel. Vollständige 13 Klassenkataloge unter dem Replikationsbudget.
Definition in MongoDB samt Backup aktualisiert; alle 261 Definitionen DB-identisch.
Getesteten Build installiert und Backend/Dedicated/Editor neu gestartet.

Der definierte Gewinn von fünf Wut bleibt ausdrücklich beim späteren
Sonderressourcenanschluss. Der Skill ist deshalb hinsichtlich Angriff/Bewegung
angeschlossen, nicht hinsichtlich dieses Wutgewinns. Persönlicher Sichttest am
Gladiator und endgültige Animation sind nicht behauptet. Tooltips unterscheiden
beide Schadensphasen, drei Folgeziele und vier verschiedene Gesamtziele.
Nachweise: tmp/breakthrough-native-tests.log, tmp/breakthrough-js-tests.log,
tmp/breakthrough-build-fixed.log, tmp/breakthrough-install.log.
