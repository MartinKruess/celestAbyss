# Blauer Slime – erster Gestaltungsentwurf

Der Nutzerentwurf ist eine weiche ovale Jelly-Kreatur mit leicht unregelmäßiger
Silhouette. Wilde Slimes haben kein Gesicht. Gezähmte bekommen später ein
zuschaltbares Gesicht und gegebenenfalls Sonderformen. Der erste Entwurf ist
blau, mit ungefähr 80 Prozent Deckkraft in der Mitte und dichteren Rändern.

Die separate Vorschau zeigt ruhiges Wabbeln, Zusammenziehen und Hüpfen, einen
Körperstoß sowie das Zusammensacken zu einer flachen Pfütze. Das sind visuelle
Entwürfe. Sie vergeben keinen Schaden und legen keine Treffer- oder Zähmregeln
fest. Die gemeinsame Sichtabnahme erfolgt vor der eigentlichen Monsteranbindung.

## Quellen und Unreal-Assets

- `unreal/GenerateSlimeSource.py` erzeugt ein geschlossenes Mesh mit 2.498
  Punkten und 4.992 Dreiecken. Einheiten sind Zentimeter, die Hochachse ist Z,
  der Ursprung liegt am Boden. Das Grundmodell ist 76 cm hoch.
- `unreal/ArtSource/Creatures/Slime/SM_Slime_Body.obj` bleibt als editierbare
  Quelle für Blender erhalten. Beim Import in Blender entsprechen 100 dieser
  Einheiten einem Meter. `source.json` enthält die Mesh-Prüfdaten.
- `unreal/BuildSlimePrototype.py` importiert das Mesh und erzeugt Material,
  blaue Instanz, Vorschau-Map und Sequenz unter
  `/Game/Creatures/Slimes/Prototype`.
- `unreal/PreviewSlimePrototype.py` öffnet die Vorschau und startet den Ablauf.
  Mit `-SlimeCapture` werden feste Ansichten und Bewegungsphasen aufgenommen.
  Der normale Aufruf startet die separate Simulation mit einer wiederholten
  achtsekündigen Vorschausequenz.

Die Grundform ist ein exportierbares Static Mesh. Kleine Oberflächenbewegungen
kommen aus dem Unreal-Material; die ersten großen Verformungen sind
Transformspuren in einer Level Sequence. Eine OBJ-Datei enthält diese
Unreal-Material- und Sequenzlogik nicht. Bei späterer Blender-Arbeit kann das
Mesh weiterverwendet und um ein Rig oder Shape Keys ergänzt werden.

## Geprüfter erster Stand

Am 18. November 2026 im getrennten Unreal-Vorschauprojekt mit den SM6-/Substrate-
Renderer-Einstellungen des Spiels gebaut. Importierte Maße: 117,84 × 104,11 ×
76 cm. Geschlossene Topologie, Dreiecksausrichtung und Bodenursprung geprüft.
Build ohne Fehler; sechs feste Renderansichten einschließlich Sprung,
Körperstoß, Pfütze und Draufsicht erzeugt. Die erste überbelichtete Beleuchtung
wurde nach Bildprüfung reduziert. Grundform, Sprung, Körperstoß und Pfütze in
den korrigierten Bildern betrachtet. Gestalterische Nutzerabnahme bleibt offen.

Acht neue Assets sind unter dem oben genannten Contentpfad im Repository und
im eigentlichen Spielprojekt installiert und per SHA256 abgeglichen. Der
Abgleich steht in `unreal/ArtSource/Creatures/Slime/unreal-assets.json`.
Renderbilder stehen unter `output/slime-prototype`. Eine echte Monster-/Pet-
Anbindung mit serverbestätigtem Angriff und Tod folgt nach der Sichtabnahme.

## Angriffsüberarbeitung

Der Angriff springt nach kurzem Ausholen etwa einen Meter vorwärts und rund
95 cm hoch. Beim Kontakt dellt sich die Vorderseite lokal ein. Anschließend
federt der Körper in einem kleineren Bogen zurück an den exakten Ausgangspunkt.
Die normale Hüpfbewegung und das Zusammensacken bleiben erhalten.

`SlimeMotion.py` enthält die gemeinsame Bewegungsbahn und Materialverformung.
Nach dem Grundaufbau aktualisiert `UpdateSlimeAttack.py` die Angriffsspuren und
erzeugt `LS_SlimeAttackReview`. Der Vorschauaufruf mit `-SlimeAttackOnly` zeigt
diesen Angriff als eigene Schleife. Interaktiv das Skript über `-ExecCmds="py
D:/Projects/celestAbyss/unreal/PreviewSlimePrototype.py"` ausführen.

Übergänge, positive Skalierung, Bodenfreiheit und Rückkehr wurden rechnerisch
geprüft. Sieben feste Renderbilder unter `output/slime-attack` zeigen Ausholen,
Hin- und Rücksprung sowie die Eindellung aus mehreren Ansichten. Der Nutzer
hat Grundform und neue Angriffsbewegung am 18. November 2026 gestalterisch
bestätigt.

## Erster Gegner im Spiel

`data/creatures/blue-slime.json` enthält die anschließend festgelegten
Level-1-Werte: 48 Leben, 8 physischer Angriff, Attack Speed 0,65, physische
Abwehr 3,7 und magische Abwehr 2,1. `buildDevMapConfig.js` löst sie über die
vorhandene gemeinsame World-Kurve auf. Leben wächst mit 1,065 pro Level,
Angriff und Abwehr mit 1,04; Attack Speed bleibt gleich.

In der Testarena ersetzt `CelestDevSlime` ausschließlich den dritten,
neutralen Wolf an Position (3800, −900), auf Level 65. Die zwei anderen
Wölfe bleiben Level 50. Ergebnis: 2.702 Leben, 98,45 Angriff, 45,53 physische
und 25,84 magische Abwehr. Loot und Respawn verwenden die bisherigen
Testgegnerregeln. Der Slime besitzt eine eigene Begleiterkarte.

Der Dedicated startet den Angriff und prüft beim Kontakt erneut Ziel,
Reichweite und Sichtlinie. Die Kurve aus `SlimeMotion.py` wird durch
`ExportSlimeMotion.py` für die native Darstellung gebacken und auf den
Angriffstakt skaliert. Ein sichtbarer Körper führt den Sprung aus; die
Bodenkollision bleibt am Ausgangspunkt des Angriffs. Zum Client gelangen
nur Beginn und Dauer des Angriffs sowie der Beginn der Todesanimation.

Prüfung und Installation am 18. November 2026: 18 Node-Prüfungen, 41 native
Kampfgruppen (einschließlich Slime-Kontakt, Zielverlust, Tod, Respawn und
13-Klassen-Katalogprüfung) sowie 14 native HTTP-Tests mit 29 Requests bestanden.
Der zentrale Installer hat 16 geänderte Dateien gesichert und per Hash geprüft.
Normaler Dedicated-Beitritt mit Dieter: Level 65, 26 Werte, 32 Skills und HUD
geladen; zwei replizierte Wölfe Level 50 und ein Slime Level 65 mit 2.702 HP.
Der blaue Körper samt Beschriftung wurde im laufenden Spiel visuell geprüft.
Der persönliche Live-Kampftest bleibt dem Nutzer überlassen; die Kampfabläufe
sind nativ geprüft. Der erste Snapshot-Helfer stoppte nach dem Zustandsnachweis
an einem falschen Mesh-Getter; dieser ist für spätere Aufrufe korrigiert.

## Zähmung und Anschluss an die vorhandene EP-Referenz

Die vorhandene Referenz aus `data/balancing/experience-rules.json` ist
verbindlich: `round(2 * 40^((Level - 1) / 44) * Artenfaktor)`. Die zwischenzeitlich
diskutierte Zahl 1,05 war ein Beispiel und wurde nicht übernommen. Die
World-Referenz verweist über `rewards.experienceOnKill.reference` auf die
bestehende Regel, sodass keine zweite Wachstumskonstante gepflegt wird.
Der Grauwolf hat Faktor 1 (Level 50: 122 EP). Der Slime hat Faktor 0,5
(Level 1: 1 EP, Level 65: 214 EP). Erst nach dem Artenfaktor runden.
Spieler-/Pet-Levelanforderungen und gespeicherter Fortschritt bleiben bestehen.

Der Slime nutzt den gewöhnlichen Bindungsstein und dieselbe vorläufige
maximale Basiszähmchance wie der Grauwolf: 70 Prozent, weiterhin abhängig
von Lebensanteil und Tamen-Rang. Startprüfung, Aggro, Cast, Ziel-Lebenszyklus,
Ressourcenverbrauch und Namensangebot verwenden die gemeinsame Zähmung.
`IsTamable` und `ResolveCreatureTaming` ersetzen die bisherige Wolfsbeschränkung.

Der Fang startet auf Level 1: 24 Leben, 4 physischer Angriff, 1,85 physische
und 1,05 magische Abwehr, Attack Speed 0,65. Formation, Inventar, Lager,
Beschwören, Zurückrufen, Buffs, Heilung, Vertrauen und EP nutzen die vorhandenen
Pet-Pfade. Die eigene Karte heißt `pet-card-world-blue-slime`. Das beschworene
Pet zeigt den blauen Slime-Körper; Bewegung und Sprungangriff werden lokal aus
kleinem repliziertem Darstellungszustand berechnet. Der Treffer bleibt auf
dem Dedicated und wird einmal beim Kontakt geprüft.

Dieser Anschluss ist gebaut und installiert: 61 Node-Prüfungen, die 41
Kampf-Testgruppen, 14 HTTP-Tests und `Celest.InventorySlice.Core` bestanden.
Der zusätzliche native Test prüft Slime-Fang, Level-1-Identität/Werte,
Beschwörungsdarstellung, einmaligen Kontakt und Kartenwechsel. Das Backend
wurde nach regulärer Abmeldung neu gestartet; 15 geänderte Plugin-Dateien
sind mit Backup und Hashprüfung übernommen. Regulärer Dieter-Beitritt mit
Level 65, 26 Werten, 32 Skills und HUD geprüft. Die neue Slime-Karte ist im
Admission-Katalog enthalten, neun gewöhnliche Steine sind vorhanden. Der
Slime-Gegner ist im Live-Viewport sichtbar. Ein persönlicher Live-Fang und
die Sichtabnahme des beschworenen Slimes stehen noch aus. Der Snapshot-Helfer
hatte beim optionalen Lesen der nicht exponierten Toolbar-Bindings abgebrochen;
diese Zusatzabfrage ist entfernt. Charakter-, Gegner- und Kartenprüfung waren
zu diesem Zeitpunkt bereits erfolgt.

## Spätere Arbeit

Grün kann eine Farbvariante der Familie werden. Rot, Lila und Hellblau-Weiß
sollen eigene visuelle Merkmale erhalten. Drei Größen sind vorgesehen; ihre
Maße sind noch nicht festgelegt. Das erste Modell bekommt keine erfundenen
zusätzlichen Seltenheiten oder Skillzuweisungen. Gesicht, Sonderformen und
ein eigenes Kartenporträt folgen später.

## Git-Sicherung und Prüfstand – 18. November 2026

Slime-Modell, Materialien, Vorschausequenzen, Quellen, Sichtprüfungsbilder sowie
Gegner-, Zähmungs- und Begleiteranbindung werden gemeinsam versioniert.
Erneuter Backend-Gesamtlauf vor dem Commit: 762 Tests, davon 760 bestanden.
Die bereits am Integrationsstand bekannten Fehler bleiben offen:
`tests/skillTree.test.js` (Butcher, Skill 14) und
`tests/timedDamageSimulation.test.js` (Butcher Schmetterschlag).
Alle acht Unreal-Assets stimmen mit dem SHA256-Manifest überein.
Build, native Tests und Dedicated-Beitritt wurden für diese Git-Sicherung
nicht erneut ausgeführt; die vorherigen Prüfungen sind oben dokumentiert.
Persönlicher Live-Fang und Sichtabnahme des beschworenen Slimes bleiben offen.
