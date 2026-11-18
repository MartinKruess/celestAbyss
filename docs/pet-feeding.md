# Pet-Vertrauen, Füttern und erste Slime-Entwicklung

## Verbindliche Spielregeln

- Gemeinsame Kills mit tatsächlichem Kampfbeitrag des beschworenen Pets geben
  einen Prozentpunkt Vertrauen pro vier Kills. Bei 200 Kills ist dieser Anteil
  mit 50 Prozent voll. Die bestehenden Attributboni bleiben zunächst bestehen.
- Ab Pet-Level 10 zählt ausschließlich beschworene Onlinezeit. Nach 60 Minuten
  ist eine Fütterung möglich. Zurückrufen und Ausloggen pausieren den Timer;
  ein Teil einer Stunde bleibt gespeichert. Hunger stapelt sich nicht.
- Hunger verursacht keine Nachteile: keinen Schaden, Werte- oder Vertrauensverlust.
  Ohne Fütterung bleibt der Zustand stehen. Nach gültiger Fütterung beginnt die
  nächste Stunde. Es gibt keinen sichtbaren Timer, keine Hungeranzeige und kein
  Tutorial. Im Stand ist ein gelegentliches Doppelhüpfen als Entdeckungshinweis
  vorgesehen. Nach 25 vertrauenswirksamen Fütterungen entfällt dieser Hinweis.
- Der Wolf frisst Fleisch. Jede der ersten 25 gültigen Fütterungen gibt zwei
  Prozentpunkte Vertrauen; weiteres Füttern bleibt freiwillig und ohne Bonus.
  Fleisch ist vorläufig beim Testhändler für 10 Gold pro Stück erhältlich.

## Blue-Slime: Futterwahl und Entwicklung

Nur der ursprüngliche Blue Slime erhält diese erste Entwicklung. Seine
Identität, sein Name, Level, EP, Skillpunkte, Formationsplatz und seine Karte
bleiben erhalten. Die Entwicklungsform wird zusätzlich gespeichert.

| Futter | Richtung | Geplantes Kampfprofil |
| --- | --- | --- |
| Beeren | Entwickelter blauer Slime (vorläufiger Name) | stärkerer und schnellerer Nahkämpfer |
| Eisenerz | Eisen-Slime | robuster Nahkämpfer, langsamer, härtere Oberfläche, kleinere Kontaktverformung |
| Giftpilze | Gift-Slime | Giftspucken auf Distanz und Giftwirkungen |

Jede Futtersorte zählt zunächst getrennt. Beispielsweise vier Beeren, vier Erz
und vier Giftpilze legen noch keine Richtung fest und geben noch kein
Fütterungsvertrauen. Die erste Sorte, die fünf Fütterungen erreicht, legt die
Richtung fest und gibt die ersten zehn Prozentpunkte Vertrauen. Die anderen
beiden Futterzähler werden verworfen. Andere Items werden anschließend
abgelehnt und bleiben im Inventar. Danach steigt der passende Fütterungszähler
von fünf bis 25 mit je zwei weiteren Prozentpunkten Vertrauen. Bei 25 erfolgt
die Entwicklung; dieser Anteil beträgt dann 50 Prozent. Gemischtes Füttern vor
der Entscheidung kann die benötigte Gesamtzeit verlängern. Es zählt weiterhin
höchstens eine gültige Fütterung pro beschworener Online-Stunde.

Zusätzliche aktive/passive Pet-Skills, ihre genauen Lernlevel, Zahlenwerte und
Balanceboni sind noch nicht festgelegt und werden nicht aus dem Erscheinungsbild
abgeleitet. Die vorgesehene spätere Skillvergabe muss bei einer verspäteten
Entwicklung alle bis zum aktuellen Pet-Level zulässigen Fähigkeiten nachholen.
Es gibt noch keinen vollständigen artspezifischen Pet-Skillkatalog, den dieser
Mechanikanschluss freischalten könnte. Ein späterer Level-80-Ausbau ist offen.
Heilkraut ist eine Basis-Sammelressource; eine vierte Entwicklung ist nicht
beauftragt. Ein allgemeiner Futterbeutel wurde zugunsten von Beeren verworfen.

## Vorhandene Items und Sammelstellen

Eisenerz und Heilkraut stammen aus den bestehenden Itemvorlagen. Sie werden im
Testspiel zusätzlich in den Laufzeitkatalog aufgenommen. Giftpilze und Beeren
kommen als neue Basisressourcen hinzu. Geplante höhere Kräuter-/Pilzstufen und
eine spätere Sammelquest werden dadurch nicht automatisch implementiert.

Vier gemeinsame Sammelstellen sind für die Testwelt vorgesehen: Pilzgruppe,
Erz, Heilkraut und Beerenbusch. Der aktuelle Testrespawn beträgt auf Nutzerwunsch
30 Sekunden für alle vier Ressourcen, damit kleine Vorräte rasch gesammelt
werden können. Diese Testzeit legt keinen späteren Produktionsrespawn fest.
Der Beerenbusch bleibt nach dem Sammeln sichtbar und verliert seine Beeren.
Die Paket-Meshes wählt der Nutzer zum Schluss aus; bis zur Zuordnung sind
native Formen ausschließlich mechanische Platzhalter.

## Speicherung und Zuständigkeit

Der Dedicated entscheidet über Onlinezeit, Fütterbarkeit, Itemverbrauch,
Futterwahl und Vertrauen. Backend und Datenbank validieren und speichern
getrennte Kill-/Fütterungszähler, die angebrochene Stunde, die offene Futterwahl
und die feste Richtung. Der Client bekommt das Vertrauen und die fertige Form
für die Inventaranzeige; andere Clients nur die Darstellung des aktiven Pets.
Ausführungszähler und Hungertimer sind ausdrücklich von Replikation ausgeschlossen.

Alte Spielstände behalten ihr bereits erworbenes Vertrauen. Bis zu 50 Prozent
werden als bisheriger Killanteil übernommen. Höheres altes Vertrauen bleibt als
Untergrenze erhalten, bis die neuen Anteile darüber hinausgehen. Es werden
keine vergangenen Fütterungen erfunden.

Optionaler Entwicklerparameter `-CelestPetCareDebug` (im Starter
`node unreal/StartDedicated.mjs --start --pet-care-debug`): Der Dedicated protokolliert
alle 30 Sekunden Timer, Killzähler, Fütterungszähler und Vertrauen aktiver Pets.
Die normale Benutzeroberfläche enthält diese Debugdaten nicht.

Der lokale Teststarter akzeptiert zusätzlich `--pet-care-test-minute` und setzt
damit ausschließlich auf dem lokalen Loopback-Dedicated den Hungerabstand auf
60 Sekunden. Ohne diesen Parameter bleibt es bei einer Stunde. Angebrochene
gespeicherte Zeiten bleiben erhalten; ein bereits längerer Zeitstand bedeutet
im Minutentest unmittelbar Hunger. Ein erfolgreicher Fütterungsvorgang setzt
den Timer wie bisher zurück. Die normale Oberfläche zeigt keinen Timer.

Nach bestätigtem Futterverbrauch überträgt der Dedicated nur den Startzeitpunkt
einer 1,16 Sekunden langen Darstellungsreaktion: kurzes Zusammendrücken,
Freudenhüpfer und weiches Landen. Der Slime hellt dabei kurz auf. Abgewiesene
oder wiederholte Fütterungsanfragen starten keine Reaktion. Die vorhandene
Hunger-Doppelbewegung bleibt ein separater, dezenter Hinweis im Stillstand.

Sammelstellen werden innerhalb von zwölf Metern in Blickrichtung ausgewählt;
nur dann erscheint der F-Hinweis im HUD. F startet eine Annäherung von der
aktuellen Seite. Innerhalb von 1,75 Metern hält die Figur an und fordert nach
kurzem Stillstand einmal das Sammeln an. Alle Seiten sind gleichberechtigt;
es gibt keinen festen Anlaufpunkt. Der Dedicated prüft weiterhin Sichtlinie,
Höhenunterschied, maximal 2,5 Meter Sammelabstand und Inventarrevision.
Die erhöhte Sichtlinien-Endposition verhindert Bodentreffer am Ressourcenpivot.
Eigene Bewegung, Escape, ungültige oder abgebaute Ziele brechen den Weg ab.
Blockaden und unsicherer Boden brechen ab; eine Umwegsuche ist nicht enthalten.

## Prüfstand

Stand 18. November 2026: Unreal-Build erfolgreich. `Celest.InventorySlice.Core`
prüft den vollständigen Fütterungsablauf, getrennte Vertrauensgrenzen, die
Fünferbindung und alle drei Entwicklungsrichtungen, erhaltenes Level bei später
Entwicklung, abgewiesenes Futter, unterbrochene Stunden, die Gestenfunktion und
das vollständige Reflection-Replikationsfeldverzeichnis der Begleiterdaten.
Händlerkauf und Sammelstellen sind auf Wiederholung, Reichweite, Inventarkapazität,
Entleerung und den registrierten Respawntimer geprüft. Die 25 Fütterungsstunden
werden in isolierten nativen Testwelten simuliert; keine persönlichen Pets werden
dafür hochgestuft oder vorgefüttert.

Alle 41 nativen Kampfgruppen einschließlich der 13 Klassenkataloge und 14 native
HTTP-Tests mit 29 isolierten Anfragen bestanden. Der Backend-Gesamtlauf besteht
mit 763 von 765 Tests. Die bereits vorher bestehenden Fehler bleiben offen:
`tests/skillTree.test.js` (Butcher, Skill 14) und
`tests/timedDamageSimulation.test.js` (Butcher Schmetterschlag).
170 Itemvorlagen und 255 Skillvorlagen bestehen den schreibfreien Seed-Check.
Bestehende Laufzeit-Itemdefinitionen wurden gegen den bisherigen Git-Stand
unverändert abgeglichen; nur die fünf genannten Items kommen hinzu.

Über den zentralen Plugininstaller mit Sicherung und Hashprüfung installiert.
Normaler Dieter-Beitritt mit Level 65, 26 Werten, 32 Skills und HUD erfolgt;
vier replizierte Sammelstellen und die fünf neuen Laufzeititems empfangen.
Beim Level-11-Pet ist die angebrochene Fütterungsstunde beim regulären Trennen
gespeichert und beim nächsten Beitritt fortgesetzt worden. Bisheriges Vertrauen
bleibt erhalten. Der erste zusätzliche Snapshot brach an einer privaten
Ressourceneigenschaft ab; der korrigierte Helfer verwendet öffentliche Daten.
Der abschließende Durchlauf bestätigt außerdem die bestehenden Itemnamen und
Iconpfade, vier Sammelstellen im Livebild und das reguläre Ende der Spielsitzung.
Das Level-11-Pet hat danach 222.736 ms seiner Stunde gespeichert; der vorherige
Teilstand von 186.035 ms wurde fortgesetzt. Das technische Bild
`output/pet-care/01-live-resources.png` zeigt ausdrücklich graue Platzhalter und
keine freigegebenen Paket-Meshes. Der Review-Helfer blendet dafür nur im eigenen
Client vorübergehend Figur und Pets aus, damit sie die Sammelstellen nicht
verdecken; diese Sichtbarkeit wird nicht gespeichert.

Offen bleiben Paket-Meshzuordnung und persönliche Sichtabnahme der Hungerbewegung.
Der Wolf besitzt weiterhin sein bisheriges Platzhaltermodell; seine kleine
Doppelbewegung ist ein technischer Entwurf und keine fertige Schnüffelanimation.
Die drei Entwicklungsformen haben zunächst Farbdarstellung; Eisen hat eine
verkleinerte Kontaktverformung und eine rauere Oberfläche. Ihre neuen Angriffe,
Gift-Debuffs, konkreten Werteboni und artspezifischen Skillkataloge sind noch
nicht implementiert. Der vorhandene Kampfablauf bleibt bis zu dieser Arbeit
auch nach dem gespeicherten Formwechsel bestehen.

Nachtrag: Der Testrespawn aller vier Sammelressourcen ist auf 30 Sekunden
verkürzt. Erneuter Build, InventorySlice einschließlich der vier genauen
Timerprüfungen, alle 41 Kampfgruppen und 14 HTTP-Tests mit 29 Anfragen bestanden.
Der Stand ist über den zentralen Installer übernommen und der eigene leere
Testserver neu gestartet. Die zwei oben dokumentierten Backendfehler bleiben
bekannt; Backendcode wurde für diese Zeitänderung nicht geändert.

Nachtrag zum Interaktionstest: Erneuter Build, InventorySlice, alle 41
Kampfgruppen und 14 HTTP-Tests mit 29 Anfragen bestanden. InventorySlice prüft
zusätzlich die Minutengrenze für Wolf und Slime, erhaltene alte Timerstände,
Futterbestätigung ohne Wiederholungsreaktion sowie die Phasen der Hüpffunktion.
Targeting.Approach prüft Ressourcenauswahl und radiale Annäherung von vier Seiten,
Wegsehen, Sichtblockaden, manuelles Abbrechen, Escape, Festlaufen und Fremdabbau.
Der zentrale Installer hat den geprüften Stand mit Sicherung übernommen.
Normaler erneuter Dieter-Beitritt mit 26 Werten, 32 Skills und vollständigem HUD
bestätigt; Wolf Level 15 und Slime Level 12 bleiben erhalten. Der Dedicated läuft
lokal mit dem Minutenschalter. F hat im Livebild eine Annäherung an Eisenerz,
Anhalten und Einsammeln ausgelöst. Die optische Abnahme der Futterreaktion bleibt
dem gemeinsamen Fütterungstest vorbehalten: Die zusätzliche isolierte
Bildvorschau konnte private Darstellungsfelder nicht initialisieren und gilt
daher ausdrücklich nicht als Sichtnachweis dieser Reaktion. Die zwei bekannten
Backendfehler bleiben unverändert offen.

Nachtrag zum frühen Giftfarbhinweis: Sobald Giftpilze die Fünferbindung
erreichen, erhält der noch nicht entwickelte blaue Begleiter einen leichten
türkisgrünen Stich. Erst die 25. passende Fütterung erzeugt die volle Giftform.
Der Hinweis wird aus der gespeicherten Bindung abgeleitet und nutzt einen
zusätzlichen Zustand des bestehenden replizierten Darstellungsbytes; weder
Fütterungszähler noch Bindungsregeln werden dafür an andere Clients übertragen.
Gespeicherte Entwicklung, Name und Kampfform bleiben bis zur Entwicklung
unverändert. Native Prüfungen unterscheiden den frühen Hinweis ausdrücklich
von der fertigen Form. Die Hunger-Doppelbewegung bleibt ausschließlich eine
Stillstands-Geste; sie verschiebt nur das sichtbare Modell und bremst keine
Fortbewegung.

Der Farbhinweis gilt nun für alle drei Fünferbindungen: Gift wird leicht
türkisgrün, Eisen leicht blaugrau und Beeren etwas heller blau. Die Zustände
4/5/6 des vorhandenen Darstellungsbytes unterscheiden diese Vorstufen von den
fertigen Formen 3/2/1; sie verändern keine Entwicklungs- oder Kampfregeln.
Ein zusätzliches Pet-Level-25-Erfordernis besteht dafür nicht.
Auf ausdrücklichen Nutzerwunsch wird der nächste lokale Serverstart wieder
ohne Minutenschalter ausgeführt: normaler Hungerabstand 3.600.000 ms,
gespeicherte angefangene Zeit und Fütterungsfortschritt bleiben erhalten.

Der sichtbare Slime wechselt bei einem Größensprung, insbesondere von Level 9
auf 10, über zwei Sekunden auf seine neue Größe: eine Viertelsekunde leichtes
Zusammendrücken, anschließend sanftes Ausdehnen. Die Mesh-Skalierung startet
bei der alten sichtbaren Größe und endet exakt bei der neuen. Der Dedicated
behält seine bisherigen Größen- und Bewegungsregeln; die Übergangsdaten sind
rein lokal und werden nicht repliziert. Ein neu beschworener oder beim Beitritt
bereits größerer Slime zeigt sofort seine gespeicherte Größe. Native Prüfungen
decken Schwelle, anfängliche Darstellung ohne Wiederholung und 201 Kurvenpunkte
einschließlich positiver Skalierung und exaktem Endzustand ab. Die gestalterische
Abnahme der Bewegung beim tatsächlichen Levelaufstieg bleibt separat offen.

Abschlussprüfung: Build, InventorySlice mit allen drei Vorfärbungen und
Wachstumsprüfungen, 41 Kampfgruppen und 14 HTTP-Tests bestanden. Nach zentraler
Installation und normalem Charakterbeitritt ist der leichte Giftstich am
Level-12-Pet im Livebild sichtbar. Der laufende Dedicated meldet
`intervalMs=3600000`; der tatsächliche Prozess hat keinen Minutentestparameter.
Gespeicherte Fütterungszähler und angebrochene Zeit bleiben erhalten.
Zusätzliche isolierte Modellansichten zeigen Ausgangs- und Zielgröße auf dem
gleichen Boden. Sie inszenieren ausgewählte Skalierungsposen und ersetzen
keine Sichtabnahme des zeitlichen Übergangs bei einem echten Levelaufstieg.

## Freigegebene Giftoptik in der Laufzeit (18.11.2026)

Der Begleiter nutzt nun die abgenommene Giftfassung aus
`/Game/Creatures/Slimes/Poison`. Ab der Fünferbindung steuert jeder weitere
passende Pilz den Farbregler; Pigmente und Luftblasen kommen schrittweise
hinzu. Die Endform enthält acht weiche dunkelgrüne Pigmentvolumen und
30 räumlich verteilte Luftblasen. Hülle und Inneres behalten unterschiedliche
Grüntöne. Die Außenform bleibt bis zur Entwicklung die des Blue Slimes.

Die bisherigen Vorzustände 4/5/6 werden präzisiert: 4 bleibt als früher
Giftzustand lesbar, 5/6 bleiben Eisen/Beeren. Für Gift repräsentieren 32–51
des bereits vorhandenen Darstellungsbytes die passenden Fütterungen 5–24;
3 bleibt die fertige Giftform. Keine zusätzlichen Pflegezähler werden
repliziert. Die gespeicherte Entwicklung bleibt vorher 0. Die 25. passende
Fütterung startet lokal ein 1,7 Sekunden langes Zusammenziehen und Ausdehnen
mit sanftem Einblenden der endgültigen Wölbungen. Neu beschworene Pets und
neue Betrachter zeigen sofort den vorhandenen Zustand ohne Wiederholung.
Fütterung, Vertrauen, Hungerzeit, Skills und Kampfausführung bleiben unverändert;
Giftspucken und neue Giftangriffe gehören nicht zu dieser optischen Anbindung.

Build, InventorySlice, alle 41 Kampf-/Replikationsgruppen und 14 HTTP-Tests
bestanden. Die native Prüfung deckt jede Zwischenstufe, Materialwiederverwendung,
Endform, neue Betrachter ohne Pflegezähler, identische Einschlusspositionen,
wiederholte Aktualisierungen ohne Duplikate und die positive Umwandlungskurve ab.
Ein frischer Rendering-Editor lädt die vier Produktionsmaterialien ohne
Shaderfehler und ohne Lookdev-Abhängigkeiten. Der zentrale Installer prüft
ihre Prüfsummen zusammen mit den getesteten Binärdateien.

Normaler Dedicated-Beitritt mit Dieter erfolgreich: Pawn, 26 Werte, 32 Skills
und HUD vorhanden. Slimie verwendet den Produktions-Materialparent, bei den
gespeicherten 13 passenden Fütterungen mit Fortschritt 0,49, vier Pigmenten
und 17 Luftblasen; im Livebild sichtbar. Die angebrochene Hungerzeit bleibt
erhalten, der Dedicated meldet `intervalMs=3600000` ohne Minutentestparameter.
Die tatsächliche 24→25-Bewegung wurde nativ geprüft; ihre gestalterische
Sichtabnahme bei einer echten Fütterung bleibt offen. GPU-Kostenmessung und
Cook-Prüfung stehen ebenfalls aus. Bekannte Backendfehler bleiben beim
letzten Gesamtstand 763/765 (Butcher-Skill 14 und Schmetterschlag); der
unveränderte Backendcode wurde dafür nicht erneut vollständig getestet.
