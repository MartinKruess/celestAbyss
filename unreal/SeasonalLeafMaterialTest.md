# Materialtest für saisonales Laub an der Hainbuche

## Ergebnis

Für Farbe und Blattfall ist ein gemeinsames Material mit Material Parameter Collection die bessere Architektur. Die CPU liefert Jahreszeit und Fortschritt einmal für die Welt. Die fest gebackenen Gruppenwerte entscheiden im Shader über Farbe und Sichtbarkeit. Der Versuch mit echtem Größenwachstum per World Position Offset (WPO) erreicht die visuelle Freigabe aus der Nähe noch nicht. Die geprüfte Nanite-Variante verfehlt die gewünschte Silhouette. Eine flächendeckende Einführung ist mit diesem Teststand nicht freigegeben.

Der bestehende Waldfeld-Testbaum TR029 und seine Skripte wurden nur als Vergleichsbasis gelesen. Die neue Variante baut aus demselben Quellmesh und denselben zwei zusätzlichen Blattflächen ein eigenes Static Mesh. Weitere Baumarten waren nicht Teil des Tests.

## Material und Kalender

- Die 730 zusammenhängenden Laubflächen verteilen sich auf 40 Gruppen mit je 18 oder 19 Flächen. Das entspricht 2,47 bis 2,60 Prozent je Gruppe. Eine Laubfläche kann mehrere im Atlas abgebildete Einzelblätter enthalten. Die geerbte feste Verteilung wurde zweimal mit identischem Gruppen-Hash gebacken.
- UV0 bleibt der Texturatlas. UV1 enthält Gruppen-ID und Geometrieebene. UV2 und UV3 tragen den Versatz jedes Laubvertex zum automatisch geschätzten Ansatzpunkt. Alle Gruppen verwenden dasselbe Blattmaterial. Das Static Mesh hat insgesamt zwei Material-Slots für Blattflächen und massives Holz.
- Die Material Parameter Collection `MPC_Hornbeam_Trial` verwendet `Season`, `Progress` von 0 bis 1 und `SnowAmount`. Die Variante benötigt keine Ticks pro Baum oder Blattgruppe. Die bestehenden Wetter- und Spielzeiten werden durch den Versuch nicht umgestellt.
- Im Herbst startet an jedem der ersten 40 Tage eine Gruppe. Der Shader blendet von Grün über Gelb und Rotbraun zu Braun. Ein UV-stabiles Dithermuster dünnt die Fläche im letzten Abschnitt aus. Gruppe 1 erreicht die vollständige Ausblendung an Tag 4, Gruppe 40 an Tag 43. Die Prüfaufnahmen zeigen an Tag 42 Restlaub und an Tag 43 die kahle Krone.
- Im Frühling beginnt jede Gruppe bei 18 Prozent Größe und hellerem Grün. Größe und Farbe gehen über drei Tage in den Sommerzustand über. Der fixe Punkt je Laubfläche bleibt mathematisch ortsfest. Mehrere Blätter können sich jedoch eine Fläche teilen. Einige kleine Blätter erscheinen im nahen Blick neben dem Zweig, weil der nächste brauchbare Mesh-Vertex den tatsächlichen Blattstiel nur annähert.
- Die Triebstellen verwenden eine eigene, ortsfeste Zweigebene. Eine zweite, bewegte Ebene trägt die Blattmaske. Die Sommeraufnahmen haben eine sehr ähnliche Silhouette. Die unterschiedlichen Maskenkanten bleiben im Detail sichtbar. Schnee liegt weiterhin auf dem Holz.

## Messaufbau

UE 5.8 im laufenden Windows-Editor mit DX12, Ryzen 7 5800X3D, 32 GiB RAM und RTX 3050 mit 8 GiB VRAM. Die Varianten verwendeten innerhalb eines Größenpaars dieselben Positionen, dieselbe statische Kamera, denselben Editor-Viewport und dieselbe bestehende Szenenbeleuchtung. Die separate Beleuchtung für die Illustrationen war beim Benchmark entfernt. Der Vergleich nutzt den beständigen Sommer- oder Winterzustand und misst keine laufende Tagwechsel-Last. Die alten Meshes nutzen den bestehenden Materialgruppenalgorithmus und für die Lastprobe einen gemeinsam gehaltenen Materialbestand. Die neue Variante rendert als HISM ohne Nanite. Der Vergleich umfasst damit Materialarchitektur und Instanzierung.

Pro Fall wurden 90 Frames mit dem Unreal CSV Profiler aufgezeichnet. Die ersten fünf wurden für die Auswertung verworfen. FPS entsprechen 1.000 geteilt durch den Median der Frame Time. Draw Calls beziehen sich auf den ganzen Editor-Frame. Die Werte sind Editor-Messungen und keine Messung eines gepackten Clients. Für 1 und 100 Bäume gab es zwei Durchläufe. Die Tabelle zeigt den abschließenden Lauf mit Hardware-Telemetrie. Beispielsweise lag der Sommerfall mit 100 Bäumen im ersten Lauf bei 24,28 ms alt und 18,32 ms neu.

## Gemessene Werte

| Bäume | Zustand | Variante | Frame ms Median / p95 | FPS | Game Thread ms | GPU ms | Draw Calls | Komponenten / Slots je Komponente |
|---:|---|---|---:|---:|---:|---:|---:|---:|
| 1 | Sommer | Alt | 10,87 / 11,83 | 92,03 | 6,04 | 9,78 | 419 | 1 / 7 |
| 1 | Sommer | HISM | 10,61 / 11,47 | 94,22 | 6,03 | 9,60 | 415 | 1 / 2 |
| 1 | Winter | Alt | 10,77 / 11,83 | 92,82 | 6,16 | 9,73 | 419 | 1 / 7 |
| 1 | Winter | HISM | 10,59 / 11,46 | 94,39 | 5,93 | 9,50 | 415 | 1 / 2 |
| 100 | Sommer | Alt | 24,36 / 24,93 | 41,04 | 6,45 | 23,05 | 1.110 | 100 / 7 |
| 100 | Sommer | HISM | 18,11 / 19,23 | 55,23 | 7,72 | 17,07 | 419 | 1 / 2 |
| 100 | Winter | Alt | 23,88 / 24,77 | 41,87 | 6,44 | 22,60 | 1.110 | 100 / 7 |
| 100 | Winter | HISM | 17,82 / 18,55 | 56,12 | 5,56 | 16,82 | 419 | 1 / 2 |
| 1.000 | Sommer | HISM | 85,09 / 86,94 | 11,75 | 7,62 | 84,06 | 494 | 1 / 2 |
| 1.000 | Winter | HISM | 82,92 / 84,83 | 12,06 | 7,19 | 81,90 | 494 | 1 / 2 |
| 10.000 | Sommer | HISM | 84,89 / 86,47 | 11,78 | 7,32 | 83,92 | 509 | 1 / 2 |
| 10.000 | Winter | HISM | 84,39 / 86,28 | 11,85 | 7,49 | 83,30 | 505 | 1 / 2 |

| Bäume | Zustand | Variante | Editor-RAM MiB | GPU-Speicher MiB | Editor-CPU % | GPU % | OS-Stichproben |
|---:|---|---|---:|---:|---:|---:|---:|
| 1 | Sommer | Alt | 10.546 | 6.323 | 30,11 | 95 | 1 |
| 1 | Sommer | HISM | 10.520 | 6.323 | 25,70 | 94 | 2 |
| 1 | Winter | Alt | 10.521 | 6.347 | 27,12 | 95 | 1 |
| 1 | Winter | HISM | 10.520 | 6.326 | 26,03 | 94,5 | 2 |
| 100 | Sommer | Alt | 13.474 | 7.567 | 15,13 | 97 | 2 |
| 100 | Sommer | HISM | 12.573 | 6.335 | 15,95 | 96 | 2 |
| 100 | Winter | Alt | 15.047 | 7.519 | 14,80 | 97 | 2 |
| 100 | Winter | HISM | 14.185 | 6.365 | 17,06 | 97 | 2 |
| 1.000 | Sommer | HISM | 13.903 | 6.304 | 4,40 | 99 | 9 |
| 1.000 | Winter | HISM | 13.881 | 6.303 | 3,22 | 99 | 9 |
| 10.000 | Sommer | HISM | 13.882 | 6.303 | 3,82 | 99 | 9 |
| 10.000 | Winter | HISM | 13.883 | 6.304 | 4,28 | 99 | 10 |

RAM ist das Working Set des Editorprozesses. GPU-Last und VRAM stammen von `nvidia-smi` für die ganze Grafikkarte. Die Editor-CPU-Auslastung ist über alle logischen Prozessoren normiert. Der Editor blieb zwischen Fällen geöffnet, daher können alte Allokationen und weitere aktive Programme die Speicherwerte beeinflussen. Die Stichproben zeigen keine isolierte Speicherbilanz pro Baum.

Mit 100 Bäumen sank die Frame Time im Sommer um rund 26 Prozent und im Winter um rund 25 Prozent. Bei einem Baum waren die Unterschiede klein. Ab 1.000 Bäumen war die GPU in diesem Aufbau der Engpass. Bei 10.000 waren alle Instanzen geladen, die Rendering-Distanz war auf 130 m begrenzt und der Kamerabstand auf den 1.000er Bereich gedeckelt. Wie viele Instanzen innerhalb des Sichtvolumens tatsächlich gerendert wurden, wurde nicht gemessen. Die ähnliche Frame Time belegt daher keine Skalierung auf 10.000 gleichzeitig sichtbare Bäume.

Die alte Variante mit 1.000 und 10.000 Bäumen wurde wegen des RAM-Bedarfs der 100er Probe im laufenden Editor nicht gestartet. Bei 100 alten Bäumen lag der VRAM der gesamten Grafikkarte bereits bei rund 7,5 GiB von 8 GiB. Ein A/B-Vergleich dieser beiden hohen Baumzahlen fehlt.

Die WPO-Variante hält 82.101 Mesh-Dreiecke gegenüber 58.991 im Vergleichsmesh vor, rund 39 Prozent mehr. Unsichtbares Winterlaub bleibt als Geometrie im Speicher und kann weiterhin Vertex-, Masken- und Schattenarbeit verursachen. Bei 1.000 Bäumen zeigt das der GPU-Vergleich von 84,06 ms im Sommer und 81,90 ms im Winter bei gleicher Draw-Call-Zahl. Ein eigener baumartspezifischer Winter-LOD ohne Laubgeometrie wäre hier ein überprüfbarer nächster Ansatz.

## Kompatibilität und offene Prüfungen

| Bereich | Ergebnis |
|---|---|
| Static Mesh, ISM und HISM | In Unreal mit Sommerlaub und Frühlings-WPO gerendert. HISM zusätzlich im Sommer und Winter für die Lastprobe. |
| Foliage-System | Eine echte `FoliageInstancedStaticMeshComponent` gerendert. Sommermaske und Wintermaske ändern sichtbar den Schatten auf einer Testfläche. Ein gemalter Foliage Type mit Speichern, Neuladen und Laufzeit-Streaming wurde nicht geprüft. |
| Nanite | Separates Nanite-Mesh gebaut und gerendert. Große Teile der Krone und Äste gingen in der Silhouette verloren. `Preserve Area` und ein WPO-Limit von 19 cm stellten die Qualität in dieser Probe nicht her. Dieser Pfad bleibt offen. |
| LOD | Ein automatisch auf 50 Prozent Ziel-Dreiecke reduziertes LOD1 mit erzwungener Umschaltung gerendert. Sommer-, Winter- und Frühlingsbilder waren sichtbar. Übergänge bei realer Kamerafahrt und die Stabilität der Gruppenzuordnung über weitere LODs wurden nicht geprüft. |
| Wind | Bestehendes Pivot-Painter-/Windmaterial wurde im separaten WPO-Graphen nicht weitergeführt. Zusammenspiel und visueller Vergleich mit Wind wurden nicht geprüft. |
| World Partition und HLOD | Der Editorlauf fand in der bestehenden World-Partition-Welt statt. Zell-Streaming, HLOD-Aufbau und Saisonwechsel an HLOD-Grenzen wurden nicht geprüft. Für eine Prüfung sind instanzierende HLODs mit erhaltenen UV-Kanälen geeignet. Gebackene Proxy-Materialien brauchen einen separaten Saisonpfad, wenn sie den Zustand weiter anzeigen sollen. [Epic: World Partition HLOD](https://dev.epicgames.com/documentation/unreal-engine/world-partition-hierarchical-level-of-detail-in-unreal-engine) |
| Schatten und Collision | Die Änderung der Schattenmaske zwischen Sommer und Winter ist in der Szene sichtbar. Die Blattinstanz war kollisionsfrei und blieb es in beiden Zuständen. Eine separate Stammkollision, VSM-Cache-Kosten und Spielerkollision beim Durchlaufen wurden nicht getestet. |

Flächenerhalt und WPO-Grenzen wirken auf die Verarbeitung von Nanite-Clustern. Der hier beobachtete Fehler ist ein Ergebnis dieses Mesh- und Materialaufbaus. [Epic: Nanite Technical Details](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-technical-details)

## Übertragbarkeit

Der Bake automatisiert Flächenzerlegung, stabile Gruppenverteilung, UV-Schreiben, Mesh-Export und die Grobschätzung der Ansatzpunkte. Für weitere Baumarten braucht er eine saubere Trennung oder Maske für Laub und Zweige, eine feste Referenz pro Cluster, freie UV-Kanäle sowie konsistente IDs über die LODs. Karten mit mehreren Blättern benötigen für hochwertiges Nahwachstum einzeln abgestimmte Stiele oder getrennte Geometrie. Wind-Pivots und einfache Stammkollision gehören zum jeweiligen Baumasset. Die zwei Ergänzungen an der Astspitze sind spezifisch für TR029.

Für die Open World eignet sich der gemeinsame Materialparameter als Basis. Der Lastversuch spricht für Instanzierung. Die gemessene GPU-Last, die sichtbaren Frühlingsartefakte und der offene Nanite-/HLOD-Pfad sprechen gegen eine Freigabe der jetzigen WPO-Meshvariante. Für die Fläche lohnt sich zuerst ein Test mit derselben Farb- und Maskensteuerung und kleinerem winter- beziehungsweise distanzabhängigem Mesh.

## Wiederholung

Im Unreal-Python-Pfad `unreal` aus diesem Repository hinzufügen. `PreviewSeasonalLeafMaterial.build()` baut das getrennte Mesh und die Material-Assets unter `/Game/Review/SeasonalLeafMaterial`. `save_trial()` reicht nur diese vier Assets an die Editor-Speicherfunktion weiter. `ReviewSeasonalLeafMaterial.LeafMaterialReview` bietet die Sichtprüfung `look()`, den Kompatibilitätstest `compatibility()` und die CSV-Messung `benchmark(cases, frames=90)`. Ein Fall wird als `(Variante, Baumanzahl, Winter)` angegeben. Varianten sind `alt` und `material`. `SummarizeSeasonalLeafBenchmark.py` ordnet die CSV-Exporte anhand der Editor-Logmarken zu.

Die vier Testassets waren in der Unreal-Asset-Registry der laufenden Sitzung vorhanden. Der Editor meldete erfolgreiche Speichervorgänge. Die zugehörigen Paketdateien ließen sich am gemeldeten Content-Pfad nicht unabhängig verifizieren. Der Builder im Repository erlaubt die Wiederherstellung der Variante.

Rohdaten, Hardware-Stichproben, Mesh-Audit und Sichtprüfungen liegen lokal in `output/seasonal-leaf-material`. Agentenseitig geprüfte Messwerte sind in diesem Bericht zusammengefasst. Ein Cook, Plattformtests und ein produktiver Kartenwechsel wurden nicht durchgeführt.
