# Beeren-/Wasser-Slime: Luftbläschen im blauen Gelee

Entwurf vom 18.11.2026 in der bestehenden Slime-Vergleichsmap. Die zuvor reine
Beeren-Farbreferenz besitzt jetzt 30 räumliche Lufteinschlüsse und eine etwas
durchscheinendere blaue Hülle. Der vorhandene Farbparameter (0,11 / 0,42 / 0,75),
das Körpermesh, die Skalierung und die ursprüngliche Blue-Außenbewegung bleiben
erhalten. Giftfortschritt und Gift-Endform sind exakt null; es gibt keine
Giftpigmente oder zusätzliche Außenwölbungen.

Die Luftbläschen verwenden die bereits geprüfte Verteilung des Giftentwurfs
über alle acht Raumoktanten. Ein einzelnes ISM bündelt die Kugelhüllen.
Das eigene blaue Blasenmaterial übernimmt deren langsame begrenzte Drift;
die Blasen sind innen transparent und am Rand sichtbar. Die Hülle hat zentrale
Deckung 0,50, Randdeckung 0,86 und etwas Eigenaufhellung, damit das Innere in
der dunklen Vergleichsumgebung lesbar bleibt. Die Gift- und Metallmaterialien
werden dafür nicht verändert.

Neue Materialien liegen ausschließlich unter `/Game/Creatures/Slimes/Lookdev/Water`.
`BuildWaterSlimeLookdev.py` ergänzt die vorhandene Vergleichsmap nach dem
Grund- und gegebenenfalls Metallbuilder. Ein erneuter Lauf ersetzt die 30
Instanzen im bestehenden Wasser-ISM, statt weitere Komponenten hinzuzufügen.
`-CaptureWaterSlime` speichert eine Nahaufnahme und beendet den eigenen
Vorschau-Editor. `VerifyWaterSlimeLookdev.py` prüft im frischen Rendering-Editor
die gespeicherten Instanzpositionen, ursprüngliche Farbe und Form, 30 Blasen,
acht Oktanten, Materialkompilierung und die erhaltenen Gift-/Metallmodelle.
Quellen und Berichte liegen unter `output/slime-water-lookdev`.

Dies ist eine optische Vergleichsfassung zur gemeinsamen Abnahme. Die
Laufzeitanbindung und Wasserattacken sind noch nicht Bestandteil dieses
Entwurfs. Gameplay- und Backendcode bleiben unverändert; die Gesamttests
wurden dafür nicht wiederholt. Der bekannte letzte Backendstand bleibt
763/765 mit den bestehenden Fehlern zu Butcher-Skill 14 und Schmetterschlag.
GPU-Zeitmessung und Cook-Prüfung stehen aus.

Abschluss: Der Aufbau einschließlich erneutem Befüllen des bestehenden ISM
und die Prüfung im frischen Rendering-Editor sind bestanden. Die Map enthält
weiterhin 36 Actors. Die explizite Kartenprüfung meldet 0 Fehler und die sechs
bestehenden Bounds-Warnungen der anderen Vergleichsslimes. Die drei neuen
Materialdateien und die Map sind im Spielprojekt und Repository per SHA-256
identisch. Die Gift- und Metallassetdateien sind unverändert. Die blaue
Vorschau wird über `OpenWaterSlimeLookdev.py` direkt fokussiert geöffnet.
Mit `-CaptureWaterSlime` erstellt dieser Einstieg eine neue Nahaufnahme und
lässt den Editor offen; vorhandene Bilddateien werden erst nach bestätigter
Aktualisierung als neue Aufnahme gewertet.
Die abschließende Aufnahme zeigt sichtbare blaue Blasenränder im Gelee. Sie
ist weder leer noch vollständig schwarz/weiß; wegen der dunklen Umgebung
bleibt eine automatische Belichtungswarnung offen.
