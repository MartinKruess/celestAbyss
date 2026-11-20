# Slime-Varianten im Spiel

Die freigegebenen Materialien liegen unter `/Game/Creatures/Slimes/Pets` und werden ausschließlich von gezähmten Slimes verwendet. Normale wilde Slimes behalten ihre bisherigen gesichtslosen Prototype-Materialien. Die Produktionsassets hängen nicht von der Vergleichsmap oder deren Materialien ab.

Das Gesicht sitzt im lokalen Körpermaterial: unter Level 10 unsichtbar, ab Level 10 sichtbar. Es übernimmt Körperbewegung, Verformung und das bestehende Wachstum auf Level 10 und 40. Ein zusätzlicher replizierter Bytewert überträgt nur den bestätigten Gesichtsausdruck. Zeitgeber und Futterzähler werden nicht zusätzlich repliziert.

- Neutral: freundlich.
- Kampf und Annäherung an ein gültiges Kampfziel: kämpferisch; die Metallform bildet ihre Kopfplatten aus und wird etwas glänzender.
- Bestätigtes Füttern oder tatsächlicher Levelaufstieg: kurz glücklich.
- Abgelehntes falsches Futter: kurz unbehaglich, ohne Verbrauch oder Änderung des Hungerfortschritts. Kampf hat Vorrang.

Gift verwendet die bestätigte HSV-Farbentwicklung einschließlich der Zwischenstufen 5–24, acht dunkler Pigmentvolumen und bis zu 30 räumlich verteilten Luftblasen. Die Wasser-/Beeren-Endform besitzt 30 Luftblasen. Metall übernimmt die dunkle Stahloberfläche, flachere Ruheform und geringere lokale Angriffsdelle. Die beobachtete endgültige Entwicklung löst ein Zusammenziehen und Ausdehnen aus; erneutes Beschwören spielt die Entwicklung nicht erneut ab.

Die Hungerzeit bleibt eine Stunde beschworener Onlinezeit. Gespeicherte Fütterungen, Entwicklungsrichtung, Vertrauen und Level werden nicht migriert oder zurückgesetzt. Neue Gift-/Wasserattacken und ein Vergiftungs-/Gegengiftsystem für Pets gehören nicht zu diesem optischen Einbau; ein anhaltend kranker Gesichtsausdruck braucht später einen tatsächlich vorhandenen Statuszustand.

`BuildSlimePetAssets.py` exportiert die freigegebenen Entwürfe. `VerifySlimePetAssets.py` prüft sie in einem frischen rendernden Editor und erstellt Vergleichsbilder ohne die Map zu speichern. Release-Hashes und Plugin-Installer berücksichtigen alle zehn neuen Assets.

Geprüft am 18.11.2026: finaler Development-Build, `Celest.InventorySlice.Core` einschließlich Varianten-, Gesichts-, Level-10/40-, Metallplatten- und Reaktionstests; alle 41 Combat-Reuse-Gruppen einschließlich der Replikationsverträge und aller 13 Klassenkataloge; 14 Frontendtests mit 29 isolierten HTTP-Anfragen. Frischer rendernder Editor: alle fünf Produktionsmaterialien mit positiven Shaderstatistiken, zehn Assets ohne Lookdev-Abhängigkeiten und fünf gesichtete Vergleichsbilder. Keine abschließenden Material-Compilefehler. GPU-Kosten und ein gepackter Spielbuild sind damit nicht gemessen.

Die Installation ins eigentliche Spielprojekt wurde über Release-Hashes geprüft und vorher gesichert. Der normale Dedicated-Beitritt mit Dieter wurde mit geladenem Pawn, 26 Werten, vollständigen 32 Skills und sichtbarem HUD durchgeführt. Der Client erhielt `MI_Pet_Poison`, `FaceVisible=1`, freundlichen Ausdruck, `TransitionChroma=1`, Fortschritt 0,49, vier Pigmentvolumen und 17 Luftblasen. Das entspricht den tatsächlich gespeicherten 13 Giftfütterungen von Slimie (Level 12). Der Server meldet das normale Hungerintervall 3.600.000 ms. Keine Fütterung oder Fortschrittsänderung wurde für diese Prüfung künstlich ausgelöst.

Bekannter Backend-Integrationsstand vor dieser Arbeit: 763/765 Tests; bestehende Fehler bei Butcher-Skill 14 (`skillTree.test.js`) und Schmetterschlag (`timedDamageSimulation.test.js`). Diese unveränderte Backend-Suite wurde für den optischen Einbau nicht erneut ausgeführt.

## Farbdichte im Giftkörper

Die ursprüngliche Thin-Translucent-Abdeckung ließ auf hellem Untergrund zu viel ungefärbtes Hintergrundlicht durch. Die Nachbearbeitung in `SlimeDensity.py` reduziert diesen Anteil und erhöht die optische Absorption im Zentrum. `BodyDensity=2.2` bestimmt den Exponenten der farbigen Transmission; zum Rand sinkt er auf 1,54. `ColourCoverageBoost=0.8` hebt die bisherigen Abdeckungswerte 0,50/0,86 auf 0,90/0,972. Diese Abdeckung bedeutet keine vollständig undurchsichtige Oberfläche: Die farbige Transmission bleibt aktiv. Die weiterhin sichtbaren Einschlüsse sind unverändert dreidimensional.

HSV-Farbkurve, Gesichtsberechnung, Körpergeometrie, Blasen/Pigmentanzahl und Gameplay bleiben unverändert. Es wird kein separates Kernmesh und keine zusätzliche Lichtquelle erzeugt; die stärkere Farbwirkung im Inneren entsteht über die blickwinkelabhängige Absorption im bestehenden Material. Der bestehende glänzende Fresnel-Rand bleibt erhalten.

`ReviewSlimeDensity.py` vergleicht 13, 20 und 25 Fütterungen bei derselben Kamera auf grauem und grünem Untergrund. Vorher/Nachher unterscheiden ausschließlich die beiden Dichteparameter; die Idle-Verformung läuft weiter. Die Vergleichsmap wird nicht gespeichert. `VerifySlimeDensity.py` prüft den gespeicherten Graph in einem frischen Renderer, unveränderte Farb- und Gesichtscodes und endliche Transmissionswerte für alle 21 Entwicklungsstufen. Bilder und Messwerte liegen unter `output/slime-density`.

Der Dichtestand wurde frisch gerendert und ohne Material-Compilefehler geprüft; der Build sowie erneut 41 Combat-Reuse-Gruppen und 14 Frontendtests/29 HTTP-Anfragen sind erfolgreich. Produktionsmaterial und beide zugehörigen Lookdev-Master wurden mit Sicherung und Hashvergleich im Spielprojekt installiert. Der normale Charakterbeitritt gelang mit sichtbarem Pawn und HUD. Nach dem erneuten Beitritt waren keine Pets beschworen; die automatische Prüfung des Slime-MIDs erreichte deshalb ihr Zeitlimit. Die zusätzliche Sichtprüfung des gespeicherten, neu beschworenen Slimie im laufenden Spiel bleibt dem Spieler übergeben. Die isolierten Vergleiche verwenden dieselbe Produktionsinstanz und dieselben Fortschrittswerte.

In der anschließenden gemeinsamen Spielprüfung und zum Tagesabschluss am 18.11.2026 hat der Nutzer die kräftigere Farbe und die aktuelle Slime-Darstellung ausdrücklich positiv beurteilt. Die zugehörigen Implementierungen sind lokal in `dev` integriert. Ressourceninteraktion, passende Ressourcen-Assets, Slime-Porträts und weitere Petfähigkeiten bleiben gesonderte offene Arbeiten; dieser Abschluss erklärt das Pet-System nicht zum vollständigen Endumfang.

## Portal-Austritt: erster Blue-Slime-Arbeitsstand

Nutzerauftrag vom 20.11.2026: Der normale kleine Blue Slime hüpft durch das
bestehende Portal, landet, zeigt kurz das **vorhandene Happy Face** und übernimmt
danach seine normale Pet-Bewegung. Wolf-/Drachenbewegungen im beigefügten
Portal-Konzept sind Beispiele und werden nicht mitgebaut. Andere Slime-Formen
werden getrennt abgestimmt. Die erste Zuordnung gilt für unveränderte blaue
Körper unter Level 40; keine Gift-/Metall-/Wasser- oder Riesenform.

Das eigene `UCelestSummonProfile` unter
`/Game/Creatures/Summoning/DA_BlueSlime_Summon` enthält Öffnungsgröße, Start hinter
der Ebene, Austrittsdistanz, Hüpffenster, Höhe, Happy-Face-Fenster und Gesamtdauer.
Eine optionale `UCurveVector` kann später einen eigenen Weg in Portalachsen
beschreiben. Die erste Bewegung bleibt ein parametrischer Slime-Hüpfer. Das ist
noch keine Anbindung fremder Skelettanimationen.

Der Dedicated startet das Profil nur bei einer tatsächlich bezahlten neuen
Beschwörung; wiederhergestellte Pets spielen es nicht erneut. Kosten, Cooldowns,
Zuordnung und Persistenz verwenden den bestehenden Pfad. Die Server-KI wartet
während des Austritts. Nur Profilreferenz, Startzeit, Portalgrundpunkt und Richtung
werden für die lokale Darstellung übertragen; keine neuen Skill-Katalogfelder.
Die kurze Happy-Face-Reaktion ist keine Fütterung und verändert keine Pflegewerte.
Unter Level 10 ist das vorhandene Gesicht ausschließlich in diesem kurzen
Landefenster sichtbar; danach gilt wieder die normale Regel.

Das blaue Produktionsmaterial erhält eine standardmäßig deaktivierte, private
Portalebene mit begrenzter elliptischer Öffnung. Ein Pixel-Discard erhält den
vorhandenen Transparenzpfad. Es gibt keine globale MPC oder Unsichtbarkeitsbox.
Nach dem Austritt wird die Maske deaktiviert; bei Rückruf, Kartenwechsel oder
Entfernen des Pets endet auch dessen noch aktives Eintrittsportal.

Prüfstand 20.11.2026: Build, alle 47 nativen Gruppen einschließlich
`Celest.InventorySlice.Core`, `Celest.Companions.PortalSummon` und der vollständigen
13 Klassenkataloge sowie 14 API-Tests bestanden. Der Material-Build mit den
Renderer-Einstellungen des echten Spiels erhält `BLEND_TRANSLUCENT`; die frische
Shaderprüfung meldet keine Materialfehler. Für den Builder muss Substrate im
Prüfprojekt aktiviert sein; dessen unveränderte Standardkonfiguration genügt nicht.

Normaler Dedicated-Beitritt mit Dieter (Level 65, 3442 HP, 3251 MP, 32 Skills und
HUD) geprüft. Ironie wurde über die vorhandenen Begleiter-/Skillleisten mehrfach
zurückgerufen und neu beschworen. Eine vollständige lokale Messung umfasst 115
Stichproben: Portalmaske nur am neuen blauen Pet, nach der Landung deaktiviert;
Happy Face (`FaceExpression=2`) anschließend kurz aktiv, danach wieder normal.
Slimies private Materialparameter bleiben über den gesamten Ablauf unverändert.
Bildprüfungen zeigen Austritt, Landung, Portalende und normale Darstellung.
Die zeitweilige Prüfkamerakonfiguration wurde wiederhergestellt. Die normale
Rückansicht zeigt überwiegend den Rücken des austretenden Pets; eine Drehung zum
Spieler für ein besser sichtbares Grinsen ist noch nicht gestalterisch abgestimmt.
Das ist ein erster spielbarer Arbeitsstand, keine Freigabe sämtlicher Blickwinkel.

Keine fehlgeschlagenen Gruppen im Integrationsgate. Die zuvor bekannten Arbeiten
an anderen Waffenhaltungen (insbesondere Armbrust-Standhöhe) bleiben getrennt.

### Sichtbarkeitsprüfung nach Rückmeldung

Die Figur soll im gesamten Spawnraum aus jeder Richtung unsichtbar bleiben.
Die Freigabe erfolgt pro Fragment an der Portalebene, nicht als Umschalten der
ganzen Figur und nicht über Kamera-/Blickrichtung. `VerifyBlueSlimePortalSurface.py`
rendert dafür den echten blauen Körper jeweils vollständig hinter der Ebene,
teilweise durchtretend und vollständig davor aus Front-, Seiten- und Rückansicht.
`TestBlueSlimePortalPixels.ps1` vergleicht diese neun Fälle mit leeren und
unmaskierten Kontrollbildern. Alle neun Vergleiche bestanden: hinter der Ebene
jeweils null sichtbare Körperpixel, beim Durchtreten nur ein Teil, danach die
vollständige Darstellung. Die explizite Opacity-Rückgabe zusätzlich zum Discard
ändert den normalen Transparenzpfad nicht.

Wichtig: Auch die historische Shaderfassung besteht dieselben Rendervergleiche.
Eine reine Shaderursache für die Nutzerrückmeldung ist damit nicht belegt.
Der normale Dedicated-Beitritt mit Dieter sowie eine neue Ironie-Beschwörung
wurden erneut geprüft; die frühe Aufnahme zeigt den Körper vollständig verborgen.
Die 47 nativen Gruppen und 14 API-Tests bestehen weiterhin. Die anschließende
Nutzersichtprüfung bestätigt den funktionierenden Austritt des normalen Blue Slimes.
Andere Formen verwenden weiterhin den bisherigen Beschwörungspfad ohne dieses
Blue-Profil; keine allgemeine Anbindung oder Fehlerbehebung aller Formen behaupten.

### Platzierung nach Nutzerskizze

Für den normalen blauen Slime steht das Portal nun 150 cm vor und 250 cm rechts
der Spielfigur (rund 2,92 m Abstand). Der Austritt zeigt nach links in den freien
Bereich vor der Figur. Die Landung folgt weiterhin der profil- und größenabhängigen
Austrittsdistanz. Beide Abstände sind im vorhandenen Beschwörungsprofil einstellbar;
die Platzierung dreht sich mit der Blickrichtung. Wiederhergestellte Begleiter und
andere, noch nicht animierte Kreaturenformen behalten ihren bestehenden Pfad.

Der Dedicated prüft den Boden, den Landepunkt sowie den versteckten Startbereich
und den Hüpfer über mehrere Sweeps. Ist der Austrittsraum blockiert, schlägt die
Beschwörung über die vorhandene Kein-Platz-Meldung ohne Manaverbrauch fehl.

Der Griff zur Waffe war keine Ersatz-Beschwörungsanimation: Die allgemeine
Haltungsauswahl wertete den laufenden Beschwörungs-Cast als Kampfangriff.
Beschwören (#136) und Rückrufen (#137) fordern jetzt selbst keine Waffenhaltung
an. Stadt-/Feldzustand, aktive Angriffe und Zielauswahl bleiben maßgeblich.
Eine eigene Körperanimation für die Beschwörung ist weiterhin gesonderte Arbeit.

Build, alle 47 nativen Gruppen und 14 API-Tests bestanden. Neue Regressionen
prüfen Abstand, Austrittsrichtung und gedrehte Platzierung sowie Stadt-/Feldhaltung
während Begleiterrufen für mehrere Waffenklassen. Der normale Dedicated-Beitritt
mit Dieter einschließlich Werten, HUD und Skillkatalog sowie Zurückrufen und
erneutes Beschwören von Ironie wurden geprüft. 455 Messpunkte im laufenden Client
bestätigen 150 cm nach vorn, 250 cm nach rechts und den Austritt nach links.
Die Aufnahme während des Hüpfers zeigt das Schwert weiterhin auf dem Rücken
und beide Arme unten. Die geschützten Cast-/Haltungsfelder sind über Editor-Python
nicht lesbar; deren Werte prüft die native Regression. Die Messung selbst liegt
lokal unter tmp/portal-placement-live.json, die Aufnahme unter
tmp/portal-placement-live.png.

### Rückruf des normalen Blue Slimes

Der bestehende Skill #137 startet für die normale blaue Form unter Level 40 einen
bestätigten Rückrufzustand. Andere Formen behalten ihren bisherigen Rückruf.
Kosten, Cooldown und Persistenz nutzen weiterhin UseCompanion. Der gespeicherte
Beschwörungsstatus wird bei Annahme auf false gesetzt, damit ein Verbindungsabbruch
keinen zurückgerufenen Begleiter wiederherstellt. Der sichtbare Actor bleibt bis
zum Ende erhalten. Währenddessen zählt er für Belegungs-/Doppelaufrufprüfung und
Abmeldebereinigung, nimmt aber nicht mehr am Kampf, Heilen oder Support teil.
Ein zweiter Recall kann den Ablauf nicht neu starten. Ownerverlust, Tod oder
Entfernung des Records führen weiterhin zur regulären Actor-Bereinigung.

Timing im DA_BlueSlime_Recall: 0,65 s Abschied (Happy Face mit kleinem, volumen-
erhaltendem Nicken), 0,2 s Portalöffnung, 0,2 s Strahl, 0,8 s räumliche Auflösung,
0,6 s Fragmentflugreserve und 0,25 s Schließen; insgesamt 2,7 s. Das horizontale
Portal liegt 90 cm über der Oberkante der tatsächlichen Körperbounds und behält
seine gemeinsame Größe. Der Dedicated repliziert nur Profil, Startzeit und
Portalposition; die Clients berechnen Materialfortschritt und Fragmentflug lokal.

M_Pet_Blue erhält eine neutrale zusätzliche Opacity-Maske. Bei Fortschritt 0
bleibt die vorhandene Darstellung erhalten; bei 1 sind alle Körperpixel inklusive
Gesicht verworfen. Quantisierte Meshkoordinaten und ein Integer-Hash bestimmen
die verschwindenden Zellen. Der gleiche Hash bestimmt die Geburt der Fragmente;
die Materialzellen und die 40 sichtbaren Fragmente sind keine 1:1-Zuordnung.

Technische Abweichung vom Entwurf: Wegen nicht erreichbarer Unreal-Werkzeug-
verbindung verwendet diese erste Anbindung einen nativen Instanzrenderer statt
Niagara. Ein ISM mit 40 Würfeln entsteht ausschließlich während des Rückrufs,
ohne Kollision oder Schatten. Oberfläche: flächengewichtete Dreiecksamples des
tatsächlichen SM_Slime_Body-Quellmeshes (4992 Dreiecke), im Profil gespeichert;
keine zufällige Boundsbox. Die Samples werden beim Auflösungsbeginn mit der
aktuellen Körpertransformation in Weltpositionen überführt. Ihre Größe folgt der
Körperskalierung. Die letzten Fragmente blenden vor der Portal-Schließphase aus.
Neue Meshformen brauchen passende Oberflächensamples und Materialanbindung;
eine fertige universelle Skeletal-Mesh-/Niagara-Lösung ist damit nicht behauptet.

Reproduzierbare Materialprüfung: BuildBlueSlimeRecallAssets.py mit echtem SM6-
Rendering, VerifyBlueSlimeRecallSurface.py, TestBlueSlimeRecallPixels.ps1.
Sichtbare Pixel bei 0/25/50/75/100 Prozent: vorn 752/579/417/259/0,
seitlich 1038/876/565/260/0, hinten 1642/1359/924/423/0.
Die native PortalSummon-Gruppe prüft zusätzlich profilbezogene Zeitphasen,
Abbruch eines laufenden Angriffs, Doppelaufrufsperre, isolierte Materialinstanzen,
Portalhöhe und verzögerte Actor-Entfernung. Timer müssen im isolierten Test erst
aktiviert und dann in einem folgenden Frame fortgeschaltet werden.
Alle 47 nativen Gruppen und 14 API-Tests bestehen auf dem finalen Build.
Normaler Dedicated-Beitritt mit Dieter (Level 65, 3442 HP, 3251 MP, 32 Skills,
HUD geladen), Zurückrufen und erneutes Beschwören wurden geprüft. Beim ersten
Versuch erzeugte das späte Laden der Effektressourcen einen sichtbaren Hänger;
daher werden sie jetzt mit der Klasse vorgeladen. Die Darstellung ergänzt die
bestätigte Serverzeit um eine monotone lokale Uhr, damit ein durch Ladehänger
geklemmter Clientframe den Körper nicht halb aufgelöst zurücklässt.

Erster Recall nach dem abschließenden Neustart: 492 Client-Messpunkte, Fortschritt
bis 1,0, 40 Fragmentinstanzen und maximal 29 gleichzeitig sichtbare Fragmente.
Die Phasenaufnahmen zeigen Abschied, Strahl, stückweise Auflösung, den vollständig
verschwundenen Körper mit noch fliegenden Fragmenten sowie den leeren Abschluss.
Der grüne Begleiter daneben bleibt unverändert. Lokale Messung und Bilder:
tmp/blue-recall-live.json und tmp/blue-recall-live-*.png. Wiederverwendete Portal-
Materialien stimmen per Hash zwischen Host und eigentlichem Spielprojekt überein.
Persönliche gestalterische Abnahme, Mehrclient-/Late-Join-Prüfung und Belastungs-
profiling sind noch offen; diese Einzelclientprüfung belegt sie nicht.
