# Slime-Vergleichsmap

Arbeitsstand vom 18.11.2026, noch keine gestalterisch abgenommenen Endmaterialien.

`/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev` enthält vier Slimes im
Idle-Zustand unter gemeinsamem Licht: unverändertes Original, Giftentwurf,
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

## Räumlicher Gelee-Entwurf

Der separate Gift-Master erhält die bestehende Blue-WPO-Bewegung aus
`SlimeMotion.py`. `PoisonProgress` steuert die Körperfarbe ohne statische
Schalter. Die fünf Kontrollpunkte sind Vergleichsmuster; der Farbregler ist
kontinuierlich. Der Entwurf verwendet 0,15 bei fünf und 1,0 bei 25 Pilzen,
linear dazwischen. Die Anzahl räumlicher Einschlüsse steigt dazu passend.

Die frühere Zelltextur mit aufgemalten Blasenringen ist vollständig entfernt.
An ihrer Stelle liegen weiche dunkelgrüne Pigmentvolumen und dünne Luftblasen-Hüllen
hinter einer getönten, durchscheinenden Außenhaut. Je Slime fassen zwei
ISM-Komponenten die wiederholte Geometrie zusammen. Die Einschlüsse erhalten
durch ihre räumlichen Positionen Parallaxe. Die Verteilung ist deterministisch
und wird beim nächsten Kontrollpunkt um weitere Einschlüsse ergänzt.

Sinusbewegungen mit individuellen Phasen lassen das Innere langsam in drei
Achsen driften und die Einschlussoberflächen leicht pulsieren. Es gibt keinen
zeitlichen Wrap und keine Höhengrenze, an der Elemente springen. Die
konservative Platzierungsprüfung reserviert drei Zentimeter für die WPO und
prüft die Ellipsoidgrenzen gegen das Körperprofil des unveränderten Blue-Meshs.
Das ist ein geometrisch animierter Entwurf, keine Flüssigkeitssimulation.
Die zusätzliche weiche Eigenaufhellung hält die getönte Außenhaut in der
dunklen Vergleichsumgebung lesbar; sie ist ein abstimmbarer Entwurfsparameter.
Die zuvor hellgrünen, glänzenden und länglichen Giftkörper wurden auf Wunsch
entfernt. Die Endform enthält jetzt acht kleine, sehr dunkelgrüne Pigmentvolumen
mit weichem Alpharand und ohne Glanz sowie 30 statt 25 Luftblasen. Frühere
Fütterungsstände enthalten entsprechend weniger Pigmente und Blasen.
Die Platzierung durchläuft alle acht räumlichen Oktanten des Körpers und
verteilt damit auch nach hinten und in die obere Körperhälfte. Der Builder
prüft Oktantenbelegung und schreibt Positionsgrenzen je Achse ins Protokoll.
Die Hülle ist leicht dichter: zentrale Deckung 0,50 statt 0,42, Randdeckung
0,86 statt 0,82 und etwas stärkere grüne Absorption. Der Unterschied zwischen
grün schimmernder Außenhaut und dem inneren Grünton bleibt erhalten.

`FinalForm` bleibt vor 25 passenden Fütterungen exakt null. Dadurch bleibt die
äußere Blue-Grundform samt bisheriger Bewegung erhalten. Nur die 25er-Instanz
erhält zusätzliche weiche, asymmetrische Wölbungen und langsamere, versetzte
Deformationen. Die Standfläche bleibt verankert. Die höhere Spuckform und die
eigentliche Umwandlungsanimation sind separate, offene Arbeiten.

Original-Blue, Eisen und Beeren zeigen weiterhin die bisherigen Farben. Die
beiden Blautöne wurden nicht vertauscht. Die geplante spätere Überarbeitung
des Blue-Innenlebens verändert dessen Außenform nicht; das Original bleibt
hier zunächst die unveränderte Vergleichsreferenz.

Nur die Vergleichsmap verwendet diese neuen Materialien. Bestehende
Produktionsassets, Fütterung, Persistenz, Replikation und Kampf bleiben auf dem
bisher geprüften Stand. Die petseitige Anzeige ändert weiterhin bei der
Fünferbindung und bei der vollständigen Entwicklung ihre Farbe; der neue
kontinuierliche Regler ist noch nicht im Pet-Gameplay angebunden.

## Reproduktion und Prüfung

`unreal/BuildSlimeLookdev.py` läuft in einem eigenen Rendering-Editor mit den
vorhandenen `/Game/Creatures/Slimes/Prototype`-Assets. `-SlimeLookdevCapture`
erzeugt Übersicht, Gift-Nahansicht, Übergangsreihe, Seitenansicht und eine
zweite zeitversetzte Nahansicht unter
`output/slime-lookdev/` und beendet den Vorschau-Editor. Die Map speichert eine
feste manuelle Belichtung, damit unterschiedliche Editorprojekte den Vergleich
nicht durch automatische Belichtung verändern. Der Builder prüft tatsächlich
vier Hauptmodelle und fünf Zwischenstände aus dem Level sowie die gesetzten
Materialparameter durch Read-back. Ein Shader-Compile benötigt Rendering;
ein NullRHI-Lauf genügt dafür nicht.

`unreal/VerifySlimeLookdev.py` lädt die gespeicherten Assets in einem frischen
Rendering-Editor, prüft die eindeutige Thin-Translucent-Ausgabe, die fünf
FinalForm-Zustände und die zwölf gespeicherten ISM-Komponenten an sechs
Gift-Slimes, einschließlich genau acht dunkler Pigmente und 30 Luftblasen in
beiden Exemplaren der Endform. Die drei Materialfamilien kompilieren beim frischen Laden ohne
Shaderfehler. Der Builder leert Materialgraphen ausdrücklich über eine
Momentaufnahme aller Knoten: Unreals `DeleteAllMaterialExpressions` kann in
dieser Enginefassung beim Entfernen während der Iteration Knoten zurücklassen.
Dadurch waren während der Entwicklung veraltete, unverbundene Knoten und eine
doppelte Thin-Translucent-Ausgabe entstanden. Der korrigierte Ablauf prüft
vor dem Neuaufbau einen tatsächlich leeren Graphen.

`unreal/OpenSlimeLookdev.py` öffnet ausschließlich diese gespeicherte Map.
Es verweigert den Wechsel bei aktivem Spiel oder ungespeicherter aktueller Map.
Die Assets liegen verbindlich im Repository unter
`unreal/FrontendApiHost/Content/Creatures/Slimes/Lookdev` und werden im
Spielprojekt unter demselben `/Game`-Pfad verwendet.

Die Materialkosten werden in `output/slime-lookdev/build.json` protokolliert.
Ein gemessener GPU-Vergleich oder Cook-Nachweis steht aus; die geometrische
Tiefe ist deshalb ein Arbeitsentwurf und noch keine freigegebene Spieloptimierung.
Für diese reine Vergleichsmap wurden die Gameplay-Tests nicht erneut ausgeführt.
Die Rendering-Vorschau wird in fünf Ansichten kontrolliert. Keine Aufnahme
ist leer oder vollständig schwarz/weiß; die dunkle Umgebung erzeugt weiterhin
Belichtungswarnungen in der automatischen Bildprüfung. Im eigentlichen
Spielprojekt ist die Map geöffnet und die Kartenprüfung meldet 0 Fehler und
0 Warnungen. Die übernommenen Assetdateien werden mit identischen SHA-256-Prüfsummen
kontrolliert. Die vorhandenen Produktionsmaterialien bleiben unverändert.
Die identische Nahkamera zu zwei Zeitpunkten zeigt 1,102 Prozent veränderte
Bildpunkte bei mittlerer absoluter Differenz 0,00255; Seitenansicht und
Nahansichten zeigen die räumliche Anordnung. Das ist ein Bewegungsnachweis,
noch keine gestalterische Freigabe. Der frühere harte Kulissenabschluss ist
aus der Sicht hinter den Slimes entfernt, damit er nicht als waagerechte Kante
durch die transparente Hülle erscheint.
Bekannter letzter Backend-Gesamtstand: 763/765, zwei bereits bestehende Fehler
bei Butcher-Skill 14 (`skillTree.test.js`) und Schmetterschlag
(`timedDamageSimulation.test.js`).
