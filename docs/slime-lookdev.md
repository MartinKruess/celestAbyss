# Slime-Vergleichsmap

Arbeitsstand vom 18.11.2026. Die Giftoptik ist gestalterisch abgenommen und
als eigene Laufzeitfassung übernommen. Metall besitzt jetzt einen ersten
Ruhe-/Kampfform-Entwurf; der Beeren-/Wasser-Slime besitzt nun blaue Luftbläschen
als [eigenen Vergleichsentwurf](slime-water-lookdev.md). Details zum
Metallentwurf stehen in [slime-metal-lookdev.md](slime-metal-lookdev.md).
Die [Gesichtstafel](slime-face-lookdev.md) ergänzt vier Ausdrücke für die
gezähmten Varianten sowie gesichtslose Wild-/Level-9-Vergleiche. Diese
Gesichter sind ausdrücklich noch nicht im Spiel implementiert.
Der [aktuelle Giftfarb-Vergleich](slime-poison-colour.md) erhält die 5er-/25er-
Farbanker und verstärkt die Zwischenstufen mit einer HSV-Kurve für Körperfarbe
und Lichtdurchlässigkeit. Diese Farbfassung gilt zunächst nur für die Vorschau.

`/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev` enthält vier Slimes im
Idle-Zustand unter gemeinsamem Licht: unverändertes Original, Giftentwurf,
Metall-Ruheform und hellere Beeren-Farbreferenz. Der separate Metallbuilder
ergänzt die Kopfplatten-Kampfform zwischen Metall und Beeren. Die zweite Reihe zeigt fünf
Gift-Zwischenstände bei 5, 10, 15, 20 und 25 passenden Fütterungen. Alle nutzen
das vorhandene Körpermesh. Das bestehende Idle-Wobbeln bleibt im Material.
Es läuft keine Angriffs-, Hüpf- oder Todessequenz.

## Vereinbarte Richtung

Giftige Schlieren nehmen nach der Fünferbindung zu, ebenso kleine
Lufteinschlüsse. Der blaue Körper geht allmählich ins gelblich-grüne Gelee über.
Eine etwaige Formänderung beginnt erst mit der Entwicklung nach 25 passenden
Fütterungen. Ob die erhöhte Silhouette aus der Bildreferenz zur Idle- oder nur
zur Angriffsform gehört, bleibt offen. Eine Zusammenzieh-/Verformungsanimation
für die Entwicklung ist jetzt als lokale Mesh-Bewegung angebunden.
Der erste Metallentwurf verwendet dunklen Stahl, eine matte runde Ruheform
und eine stärker glänzende Kopfplatten-Kampfform, beide mit zwei Augen.
Die Formwechselanbindung folgt nach der optischen Abstimmung.
Danach folgen Beeren und die Konsistenz des Grundslimes.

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
Deformationen. Die Standfläche bleibt verankert. Die höhere Spuckform bleibt
offen. Die Laufzeitfassung zieht sich bei der
25. passenden Fütterung für 0,3 Sekunden zusammen und dehnt sich anschließend
über 1,4 Sekunden zur endgültigen Giftform aus. Erneutes Beschwören und neue
Betrachter zeigen sofort die gespeicherte Endform, ohne die Bewegung zu wiederholen.

Original-Blue, Eisen und Beeren zeigen weiterhin die bisherigen Farben. Die
beiden Blautöne wurden nicht vertauscht. Die geplante spätere Überarbeitung
des Blue-Innenlebens verändert dessen Außenform nicht; das Original bleibt
hier zunächst die unveränderte Vergleichsreferenz.

Die freigegebene Giftfassung liegt getrennt unter `/Game/Creatures/Slimes/Poison`:
`M_Slime_Poison`, `MI_Slime_Poison`, `M_Poison_Pigments` und `M_Poison_Air`.
Sie referenziert keine Lookdev-Materialien. Weitere Vergleiche verändern die
Spieloptik dadurch nicht. Die verbindliche räumliche Verteilung liegt in
`unreal/ArtSource/Creatures/Slime/poison-inclusions.json`; der Builder und die
mit `GenerateSlimePoisonLayout.py` erzeugte C++-Tabelle verwenden dieselben Punkte.
Die räumliche Drift skaliert im Spiel mit der tatsächlichen Mesh-Größe.
Fütterung, Persistenz und Kampfregeln bleiben unverändert. Das vorhandene
Darstellungsbyte überträgt jetzt die Gift-Zwischenstände 5–24, sodass jeder
weitere passende Pilz die Farbe und schrittweise die Einschlusszahl verändert.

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

`unreal/VerifySlimePoison.py` prüft die vier gespeicherten Laufzeitmaterialien
in einem frischen Rendering-Editor, einschließlich nichtleerer Shaderstatistiken,
eindeutiger Thin-Translucent-Ausgabe und fehlender Lookdev-Abhängigkeiten.
Der Bericht liegt unter `output/slime-lookdev/runtime-verification.json`.
Der normale Dedicated-Beitritt mit geladenem Pawn, Werten, vollständigem
Skillkatalog und HUD ist zusätzlich erfolgt; der gespeicherte 13er-Zwischenstand
mit vier Pigmenten und 17 Luftblasen war im Spiel sichtbar.

Die Materialkosten werden in `output/slime-lookdev/build.json` protokolliert.
Ein gemessener GPU-Vergleich oder Cook-Nachweis steht aus; die geometrische
Tiefe ist deshalb ein Arbeitsentwurf und noch keine freigegebene Spieloptimierung.
Für die Laufzeitanbindung sind Build, InventorySlice, alle 41 Kampfgruppen
einschließlich Replikationsvertrag und 13 Klassenkatalogen sowie 14 HTTP-Tests
mit 29 isolierten Anfragen bestanden.
Die Rendering-Vorschau wird in fünf Ansichten kontrolliert. Keine Aufnahme
ist leer oder vollständig schwarz/weiß; die dunkle Umgebung erzeugt weiterhin
Belichtungswarnungen in der automatischen Bildprüfung. Im eigentlichen
Spielprojekt meldete die Kartenprüfung 0 Fehler und 0 Warnungen.
Die übernommenen Assetdateien werden mit identischen SHA-256-Prüfsummen
kontrolliert. Der zentrale Installer prüft jetzt auch die vier neuen
Gift-Materialdateien gegen die Build- und Testnachweise und sichert Vorgänger.
Die identische Nahkamera zu zwei Zeitpunkten zeigt 1,102 Prozent veränderte
Bildpunkte bei mittlerer absoluter Differenz 0,00255; Seitenansicht und
Nahansichten zeigen die räumliche Anordnung. Das ist ein Bewegungsnachweis,
die gestalterische Freigabe erfolgte anschließend durch den Nutzer.
Der frühere harte Kulissenabschluss ist
aus der Sicht hinter den Slimes entfernt, damit er nicht als waagerechte Kante
durch die transparente Hülle erscheint.
Bekannter letzter Backend-Gesamtstand: 763/765, zwei bereits bestehende Fehler
bei Butcher-Skill 14 (`skillTree.test.js`) und Schmetterschlag
(`timedDamageSimulation.test.js`).
