# Slime-Vergleichsmap

Arbeitsstand vom 18.11.2026, noch keine gestalterisch abgenommenen Endmaterialien.

`/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev` enthält vier Slimes in derselben
Idle-Grundform unter gemeinsamem Licht: unverändertes Original, Giftentwurf,
Eisen-Farbreferenz und hellere Beeren-Farbreferenz. Die zweite Reihe zeigt fünf
Gift-Zwischenstände bei 5, 10, 15, 20 und 25 passenden Fütterungen. Alle nutzen
das vorhandene Körpermesh. Das bestehende Idle-Wobbeln bleibt im Material.
Es läuft keine Angriffs-, Hüpf- oder Todessequenz.

## Vereinbarte Richtung

Giftige Schlieren nehmen nach der Fünferbindung zu, ebenso kleine
Lufteinschlüsse. Der blaue Körper geht allmählich ins gelblich-grüne Gelee über.
Eine etwaige Formänderung beginnt erst mit der Entwicklung nach 25 passenden
Fütterungen. Ob die erhöhte Silhouette aus der Bildreferenz zur Idle- oder nur
zur Angriffsform gehört, bleibt offen. Eine Zusammenzieh-/Verformungsanimation
für die Entwicklung wird erst nach der Materialabstimmung ausgearbeitet.
Danach folgen Eisen, Beeren und die Konsistenz des Grundslimes.

## Technischer Entwurf und Grenzen

Ein separater Master kopiert das bestehende Gelee-Material und erhält dessen
WPO-Bewegung. `PoisonProgress` steuert Farbe und Einschlüsse ohne statische
Schalter. Die sichtbaren fünf Kontrollpunkte sind nur Vergleichsmuster; der
Regler ist kontinuierlich und kann später jeden einzelnen Pilz darstellen.
Der aktuelle Entwurf verwendet 0,15 bei fünf und 1,0 bei 25 Pilzen, linear
dazwischen. Diese Werte sind noch keine freigegebene Spielregel.

Die inneren Muster sind eine Shader-Näherung mit drei kameraversetzten
Schichten in lokalen Koordinaten, keine Flüssigkeitssimulation. Die erste
Nahansicht zeigt noch zu flache, regelmäßige Blasenringe und dünne Linien;
Tiefe, weichere Schlieren, Unregelmäßigkeit und Gelee-Konsistenz müssen wir
gemeinsam weiter abstimmen. Die Eisen-/Beerenmaterialien zeigen lediglich
die bisherigen Farben, noch keine neue metallische oder helle Endgestaltung.

Nur die Vergleichsmap verwendet diese neuen Materialien. Bestehende
Produktionsassets, Fütterung, Persistenz, Replikation und Kampf bleiben auf dem
bisher geprüften Stand. Die petseitige Anzeige ändert weiterhin bei der
Fünferbindung und bei der vollständigen Entwicklung ihre Farbe; der neue
kontinuierliche Regler ist noch nicht im Pet-Gameplay angebunden.

## Reproduktion und Prüfung

`unreal/BuildSlimeLookdev.py` läuft in einem eigenen Rendering-Editor mit den
vorhandenen `/Game/Creatures/Slimes/Prototype`-Assets. `-SlimeLookdevCapture`
erzeugt Übersicht, Gift-Nahansicht und Übergangsreihe unter
`output/slime-lookdev/` und beendet den Vorschau-Editor. Die Map speichert eine
feste manuelle Belichtung, damit unterschiedliche Editorprojekte den Vergleich
nicht durch automatische Belichtung verändern. Der Builder prüft tatsächlich
vier Hauptmodelle und fünf Zwischenstände aus dem Level sowie die gesetzten
Materialparameter durch Read-back. Ein Shader-Compile benötigt Rendering;
ein NullRHI-Lauf genügt dafür nicht.

`unreal/OpenSlimeLookdev.py` öffnet ausschließlich diese gespeicherte Map.
Es verweigert den Wechsel bei aktivem Spiel oder ungespeicherter aktueller Map.
Die Assets liegen verbindlich im Repository unter
`unreal/FrontendApiHost/Content/Creatures/Slimes/Lookdev` und werden im
Spielprojekt unter demselben `/Game`-Pfad verwendet.

Die Materialkosten werden in `output/slime-lookdev/build.json` protokolliert.
Ein gemessener GPU-Vergleich oder Cook-Nachweis steht aus; die shaderbasierte
Tiefe ist deshalb ein Arbeitsentwurf und noch keine freigegebene Spieloptimierung.
Für diese reine Vergleichsmap wurden die Gameplay-Tests nicht erneut ausgeführt.
Die Rendering-Vorschau wurde in drei Ansichten kontrolliert. Keine Aufnahme
ist leer oder vollständig schwarz/weiß; die dunkle Umgebung erzeugt weiterhin
Belichtungswarnungen in der automatischen Bildprüfung. Im eigentlichen
Spielprojekt ist die Map geöffnet und die Kartenprüfung meldet 0 Fehler und
0 Warnungen. Elf neue Assetdateien wurden mit identischen SHA-256-Prüfsummen
übernommen. Die vorhandenen Produktionsmaterialien bleiben unverändert.
Bekannter letzter Backend-Gesamtstand: 763/765, zwei bereits bestehende Fehler
bei Butcher-Skill 14 (`skillTree.test.js`) und Schmetterschlag
(`timedDamageSimulation.test.js`).
