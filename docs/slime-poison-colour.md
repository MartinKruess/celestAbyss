# Giftfarbübergang: sattere Zwischenstufen

Vorschau vom 18.11.2026. Auf Nutzerwunsch zunächst nur in der Testmap;
die Übernahme ins Spiel folgt nach der gemeinsamen Sichtprüfung.

Die bisherigen Farbwerte bei fünf und 25 passenden Fütterungen bleiben
unverändert. Dazwischen führt eine HSV-Farbtonkurve über Türkis zum Giftgrün.
Die Sättigung folgt einer separaten Kurve; die Helligkeit bleibt überwiegend
an den bisherigen Werten orientiert. Die Lichtdurchlässigkeit erhält ebenfalls
einen gesättigteren Verlauf, damit die transparente Hülle die mittleren
Stufen weniger milchig erscheinen lässt. Deckung, innere Aufhellungsparameter,
Blasen, Pigmente, Gesichter und Formbewegung bleiben erhalten.

`SlimePoisonColor.py` enthält HLSL und eine numerische Referenz derselben Kurve.
Die Überblendungsstärke steigt nach der Fünferbindung weich an, wirkt zwischen
etwa acht und 20 Pilzen deutlich und läuft zur 25er-Farbe wieder aus.
`TransitionChroma=0` zeigt den bisherigen RGB-Verlauf, 1 die neue Vorschau.
Der Parameter wird nur für die Vorschau eingeführt und ist kein repliziertes
Spiel- oder Pflegedatum.

`ReviewSlimePoisonColor.py` aktualisiert ausschließlich die beiden Vorschau-
Master `Lookdev/M_Slime_Lookdev` und `Lookdev/Faces/M_Face_Poison`. Mit temporären
dynamischen Materialinstanzen rendert er vorher/nachher aus derselben Kamera
unter demselben Licht. Er speichert keine Änderungen an den Instanzen oder
der Map. Wabern und Blasenbewegung laufen zwischen den Aufnahmen weiter.
`OpenSlimePoisonColorLookdev.py` öffnet die Testmap mit Blick auf alle fünf
Giftpilz-Kontrollpunkte.

Die numerische Prüfung bestätigt identische Farbanker bei 5/25, höhere
Körper- und Transmissionssättigung für jede Fütterung 8–20 sowie endliche Werte
im Bereich 0–1 für 2002 Stichproben. Körper-Sättigung an den Kontrollpunkten:

| Pilze | Bisher | Vorschau |
| --- | --- | --- |
| 5 | 0,926 | 0,926 |
| 10 | 0,852 | 0,935 |
| 15 | 0,761 | 0,944 |
| 20 | 0,720 | 0,954 |
| 25 | 0,963 | 0,963 |

`VerifySlimePoisonColorLookdev.py` lädt die gespeicherten Vorschau-Master in
einem frischen Rendering-Editor und prüft Code, Parameterverbindungen,
Shaderstatistiken und unveränderte Fütterungsstände. Beim Ergänzen der Pins
kompilierte Unreal vorübergehend unvollständige Zwischenzustände und meldete
fehlende Chroma-Eingänge; diese Zwischenmeldungen gelten nicht als Prüfergebnis.
Berichte und A/B-Aufnahmen liegen unter `output/slime-poison-colour`.

Die eingefrorenen Produktions-Giftmaterialien und der C++-Laufzeitcode werden
in diesem Schritt nicht verändert. Gameplay-/Backendgesamttests werden für
diese rein optische Vorschau nicht wiederholt. Bekannter Backendstand bleibt
763/765 mit den bestehenden Fehlern bei Butcher-Skill 14 und Schmetterschlag.
GPU-Zeitmessung und Cook-Prüfung stehen aus.

Abschluss: Der frische Rendering-Lauf bestätigt beide verbundenen Chroma-
Eingänge, die vollständigen Shader und die unveränderten Fütterungsparameter.
In diesem Lauf treten keine Materialkompilierungsfehler auf. Die zwei
Vorschaumaterialien sind im Spielprojekt und Repository per SHA-256 identisch;
die Mapdatei und die Prototype-, Produktions-Gift-, Metall- und Wasserassets
bleiben unverändert. Die A/B-Bilder zeigen kräftigeres Türkis bei zehn und
satteres Türkisgrün/Grün bei 15 und 20 Pilzen. Die 5er-/25er-Farbanker bleiben
rechnerisch identisch; zeitabhängige Reflexe können zwischen Bildern variieren.
Die zwei geprüften Aufnahmen sind weder leer noch vollständig schwarz/weiß.
Die dunkle Vergleichsumgebung führt in beiden zu einer automatischen
Belichtungswarnung. Die aktualisierten Vorschaumaterialien wurden vor der
Übernahme im Spielprojekt unter `Saved/PoisonColourLookdevBackup` gesichert.
