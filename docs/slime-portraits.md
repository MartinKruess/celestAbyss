# Slime-Porträts

Die vier vom Nutzer freigegebenen Bilder werden unverändert unter
`unreal/UI/Portraits/Slimes` gesichert. Die persönliche Downloadsortierung bleibt
unverändert. Der bestehende Bildhintergrund wird für diesen Vergleich beibehalten.

| Quelle | Pet-Zustand | Unreal-Textur unter `/Game/UI/Icons/Inventory` |
| --- | --- | --- |
| blueslime.png | Blue-Slime-Grundform, Evolution 0 | T_CompanionBlueSlime |
| giantblueslime.png | Entwickelter blauer Slime/Wasserform, Evolution 1 | T_CompanionGiantBlueSlime |
| ironslime.png | Eisen-Slime, Evolution 2 | T_CompanionIronSlime |
| greenslime.png | Gift-Slime, Evolution 3 | T_CompanionPoisonSlime |

Der Dateiname Giant Blue legt keinen endgültigen neuen Spielnamen fest. Bereits
benannte Pets behalten ihren individuellen Namen. Ihr Hovertext zeigt zusätzlich
die tatsächliche Form und das Level. Die Zuordnung hängt an der abgeschlossenen
Evolution; ein nur teilweise grün gefärbter Blue Slime behält bis dahin sein
Grundporträt. Es werden keine Futterzähler oder neuen Anzeigefelder repliziert.

Eine zentrale Zuordnung versorgt Inventar-/Lagerkarten, die Formationsplätze
und die Formationsporträts im HUD. Die feste Itemkarte verwendet dieselbe
Instanzzuordnung. Katalogdefinitionen werden dafür nur lokal zur Anzeige kopiert.
Der bestehende Grauwolf behält sein bisheriges Porträt. Hintergrundvarianten und
größere optische Unterschiede beim Giant Blue werden erst nach dem gewünschten
Test im tatsächlichen kleinen Slot beurteilt.

Import: UI-Texturgruppe, sRGB, Editor-Icon-Kompression, keine Mipmaps und maximal
512 Pixel für die UI-Ressource. Die Original-PNGs bleiben vollständig erhalten.
`ImportSlimePortraits.py` prüft die Einstellungen und schreibt Quellhashes nach
`output/slime-portraits/import.json`. Release-Hashes und Installer berücksichtigen
alle vier neuen Texturen.

Prüfung am 19.11.2026: Editor-Build, InventorySlice, alle 41 CombatReuse-Gruppen
und Frontend-Vertragstests (14 native Tests/29 isolierte HTTP-Anfragen) bestanden.
Die native Prüfung deckt alle vier Formzuordnungen, Hovertexte, Karten und die
unveränderte Katalogdefinition ab. Installation im eigentlichen Spielprojekt
erfolgreich. Normaler Dedicated-Beitritt mit Dieter, 26 Werten, vollständigem
32er-Skillkatalog und HUD erfolgt; die Blue-Porträts bei Ironie und Slimie sind
im sichtbaren HUD geprüft. Die drei fertigen Evolutionen wurden dabei nicht
am gespeicherten Charakter erzeugt; ihre Erkennbarkeit im kleinen Slot bleibt
für den gewünschten Spieltest offen.

Der erste Dedicated-Start traf auf das noch startende Backend und wurde durch
die Speicherprüfung gesperrt. Nach bereitem Backend und bewusstem Zurücksetzen
der lokalen Startsperre lief der normale Start erfolgreich. Die automatische
Python-UI-Prüfung konnte daher zunächst nicht beitreten; die Live-Prüfung erfolgte
anschließend anhand des Spielbilds und der geladenen Charakterdaten im Log.
Bekannter, unveränderter Backend-Gesamtstand vom vorherigen Integrationsstand:
763/765 Tests bestanden; Fehler bei Butcher-Skill 14 und Schmetterschlag.
Für diese reine UI-Zuordnung wurde die Backend-Gesamtsuite nicht erneut gestartet.
