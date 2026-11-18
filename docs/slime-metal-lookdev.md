# Metall-Slime: erster Formentwurf

Stand 18.11.2026: Beide Metallformen und die Oberflächen wurden vom Nutzer
optisch angenommen; die Augen bleiben zur Feinabstimmung offen. Die bestehende
`/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev` ist geöffnet. In der Hauptreihe
stehen jetzt Original-Blue, Gift, Metall-Ruheform, Metall-Kampfform und die
Beeren-Farbreferenz; darunter bleiben die fünf Gift-Zwischenstände erhalten.

Die Ruheform verwendet den bestehenden Slimekörper breiter und flacher
(Skalierung 1,06 / 1,06 / 0,82), eine undurchsichtige Stahloberfläche mit
Metallic 1 und Roughness 0,46 sowie zwei kleine dunkle Augen mit gedämpften
bläulichen Innenflächen. Ein Mund ist nicht hinzugefügt. Die Kampfreferenz
zeigt denselben Körper mit vier aus der Kopfoberfläche hervortretenden
Stahlwölbungen und Roughness 0,30. Die Plattenränder tauchen in die Körpermasse
ein; sie tragen keine Nieten und besitzen keine eigene Fremdmaterialfarbe.

Körper, Augen und Kopfplatten nutzen dieselbe langsame, begrenzte
WPO-Bewegung in gemeinsamen Weltkoordinaten relativ zum Körperursprung.
Die Standfläche bleibt verankert. Das regelmäßige hochfrequente
Oberflächenmuster des ersten Versuchs wurde nach der Bildprüfung entfernt.
Die Ruheform ist sichtbar matter als die Kampfreferenz. Beide sind Entwürfe;
die statisch getrennten Formen bilden noch keinen animierten Übergang ab.
Auf-/Abbau der Platten und die Kampfzustandsanbindung folgen nach der
gemeinsamen optischen Abstimmung. Gameplay, Pet-Fütterung und Produktions-
Giftmaterialien sind davon unberührt.

## Reproduktion

`unreal/BuildMetalSlimeLookdev.py` ergänzt eine bereits bestehende Vergleichsmap
im Rendering-Editor ohne aktive Spielsitzung oder ungespeicherte Map.
Der Grundbuilder `BuildSlimeLookdev.py` baut zunächst die Basismap neu;
danach den Metallbuilder ausführen, um die beiden Metallformen wiederherzustellen.
Die Quellgeometrie der vier Kopfplatten erzeugt
`unreal/GenerateMetalSlimePlates.py`; OBJ und Importassets bleiben im Repository.
Die neuen Assets liegen ausschließlich unter
`/Game/Creatures/Slimes/Lookdev/Metal`.

`unreal/CaptureMetalSlimeLookdev.py` erzeugt Front-, Seiten- und zeitversetzte
Ansichten unter `output/slime-metal-lookdev` und stellt danach beide Formen
nebeneinander im sichtbaren Editor dar. `VerifyMetalSlimeLookdev.py` lädt die
gespeicherte Map im frischen Rendering-Editor und prüft Materialparameter,
Augenzahl, Kopfplattenmesh sowie erhaltene Gift-Zwischenstände und Einschlüsse.
Die Shaderstatistik liegt bei 181 Vertex- und 201 Pixel-Instruktionen unter
Substrate mit Blendable-GBuffer; sie ersetzt keine GPU-Zeitmessung.

Die Kopien zwischen Spielprojekt und Repository werden per SHA-256 verglichen.
Die abschließende Prüfung im frischen Rendering-Host mit den Spieleinstellungen
(Substrate 1, Blendable 0, virtuelle Schatten 1) bestätigt alle 36 Actors,
zwei Augen je Metallform, die Kopfplatten und alle Gift-Zwischenstände.
Die explizite Kartenprüfung meldet 0 Fehler und sechs bereits bestehende
Warnungen zu vergrößerten Schatten-Bounds der Vergleichsslimes. Die zehn
zusätzlichen Bounds-Warnungen des ersten Metallversuchs sind behoben; die
neuen Metallobjekte verwenden wie das ursprüngliche Körpermesh BoundsScale 1.
Die fünf geprüften Aufnahmen sind weder leer noch vollständig schwarz/weiß.
Die dunkle Vergleichsumgebung erzeugt fünf automatische Belichtungswarnungen;
die Modelle bleiben vor dem Hintergrund lesbar. GPU-Zeitmessung und Cook-Prüfung
stehen aus. Die Produktions-Giftassets sind per Prüfsumme unverändert.
Vor dem Umbau wurde die bestehende Map im Spielprojekt unter
`Saved/MetalLookdevBackup/20261118-201747` gesichert. Ein älterer eigener
Editorversuch blockierte zunächst das Speichern; nach dem Verwerfen seines
unvollständigen Materials ließ sich die aktuelle Map erfolgreich speichern.
Die fehlgeschlagenen Zwischenstände sind keine Abschlussnachweise.
Für diese reine Vergleichsmap sind keine Gameplay- oder Backendänderungen
entstanden; die entsprechenden Gesamttests wurden nicht wiederholt. Bekannter
Backendstand bleibt 763/765 mit den bestehenden Fehlern zu Butcher-Skill 14
und Schmetterschlag.
