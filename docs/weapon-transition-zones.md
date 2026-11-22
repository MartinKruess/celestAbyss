# Waffen an Gebietsübergängen

Abgestimmter Vertrag vom 20.11.2026. Die Vorlage ist ein skalierbares, gerichtetes
Rechteck: lokales +X zeigt zum Kampfgebiet, -X zum sicheren Gebiet. Alle vier
seitlichen Außenflächen werden ausgewertet. Innerhalb des Feldes lösen Anhalten,
Umdrehen und Bewegung nichts aus. Bei seitlichem Zugang entscheidet die sichere
beziehungsweise äußere Hälfte des Randes; direkt auf der Mittellinie bleibt der
bisherige Zustand bestehen. Ein überquerter X-Rand entscheidet nach Durchgangsrichtung.

Ein Trigger setzt einen gewünschten Zustand. Bereits gezogen/ziehend sowie bereits
verstaut/wegsteckend starten bei gleicher Anforderung nicht neu. Bei echter Umkehr
wird dieselbe Clipposition in die Gegenrichtung weitergeführt. Ein schneller Schritt
über das gesamte Feld wird ebenfalls erkannt. Höhe und Breite bleiben konfigurierbar.

Die Testmap verwendet zwei Boxen an der Trennwand X=1950, Y=-550/+550, mit
Halbausdehnung 100/250/180 cm: je ein Meter vor und hinter der Mauer, fünf Meter
Gesamtbreite. `PlaceWeaponTransitionZones.py` sichert vor dem Platzieren die Map
einschließlich externer Akteure. Bestehende Geometrie und die Vorschau-Maps bleiben erhalten.

## Laufzeit

- Der Dedicated wertet Übertritte aus und hält die Gebietspräferenz pro Charakter.
  Das vorhandene replizierte Byte `BowPresentation` überträgt den Ergebniszustand
  für Besitzer und Beobachter. Keine neuen Rang-/Katalogfelder werden repliziert.
- Draußen ist Stufe 2 bereits bewaffnet. Nach Angriffen bleibt diese Stufe erhalten.
  Es gibt keinen 45-Sekunden-Timer und kein wiederholtes Ziehen nach jedem Angriff.
- Die vorhandene Ritter-Abstufung bleibt: Feld = Schild am Unterarm, Schwert am
  Gürtel; Angriffsvorbereitung = Schwert ebenfalls in der Hand.
- Ziehen und Wegstecken werden im nativen Postprocess ab `spine_01` eingeblendet.
  Root, Becken und Beine stammen weiterhin aus der Locomotion. Vollständige
  Kampf-/Rollmontagen behalten Vorrang für ihre eigene Bewegung.
- Wegstecken benutzt zunächst die vorhandene Ziehbewegung rückwärts. Der Henker
  benutzt zunächst die Zweihand-Ziehbewegung des Abenteurers. Diese Zuordnungen
  sind technische Arbeitsstände und keine neue gestalterische Freigabe.
- `SetWeaponMounted` ist ein autoritativer Anschluss für das spätere Reittiersystem.
  Er unterbricht Kampfaktionen und übersteuert die Waffenhaltung mit Verstauen.
  Ein vollständiges Reittiersystem ist hier nicht implementiert.
- Die Zonen ändern keine Treffer-/Schadensimmunität. Beim Übergang nach sicher wird
  die laufende eigene Kampfaktion beendet. Vorhandene Gebietskampfregeln bleiben
  ansonsten zuständig.

Der initiale Testmap-Zustand wird aus dem zentralen Stadtbereich bestimmt. Andere
Maps starten standardmäßig bewaffnet; beim Spawn in einer sicheren Stadt muss die
Gebietsinitialisierung `SetFieldWeaponsDrawn(false)` setzen. Das Übergangsfeld selbst
entscheidet ausschließlich über tatsächliche Grenzübertritte.

## Schurke

Die vom Nutzer ausgewählte Laufbewegung `Anim_running_forward1` aus
`DualDagger_AnimSet/Animations/UE5/NonCombat_Anims/Running` liegt bereits auf dem
Spielskelett unter `/Game/Combat/Animations/Rogue/Locomotion/A_Rogue_FieldRun`.
Die Laufzeit lädt diese Kopie. Ihre Oberkörperbewegung ersetzt draußen die
unbewaffneten Laufarme. Die bestehenden Laufbeine bleiben erhalten.
Der Originalclip liegt im Archiv `AssetArchive/DualDagger_AnimSet`.

Die verstauten Dolche sitzen am Becken hinten seitlich. Ihre Docks werden aus dem
Griffmoment der vorhandenen Ziehbewegung bei 126/96 Sekunden abgeleitet; Handdocks
der akzeptierten Prepare-/Fight-Haltungen bleiben erhalten. Messwerte und Quelle:
`unreal/AnimationWork/Rogue/weapon-zone-bindings.json`.

Beim ersten Bake war die Standard-Kompressionsrate der neuen AnimSequence noch
30 fps bei 60-fps-Schlüsseln. Dies löste einen Editorabsturz aus. Der neue Builder
setzt auch `platform_target_frame_rate` auf 60 und begrenzt Quellabtastungen auf die
tatsächliche Cliplänge. Die gespeicherte Testmap war nicht betroffen.

## Prüfung

`Celest.Weapons.TransitionZones` prüft Randübertritte, beide Richtungen, seitlichen
Zugang, Umkehr, Stillstand, schnelle Durchquerung, Rotation/Skalierung und die
idempotente lokale Animationssteuerung. `Celest.Animation.WeaponTransitionLocomotion` prüft
zusätzlich an der wirklichen Postprocess-Schicht, dass Root, Becken und Beine bei
41 Zeitpunkten der Zieh-/Wegsteckbewegung unverändert aus der Locomotion stammen.
Native Gesamtsuite, HTTP-Prüfungen und persönlicher Spieltest werden nach Ausführung
unten mit dem tatsächlich geprüften Stand ergänzt.

Ausgeführt am 20.11.2026: alle 44 nativen Freigabegruppen, einschließlich der
vollständigen 13 Klassenkataloge, sowie 14 HTTP-Tests mit 29 Anfragen bestanden.
Plugin, Laufclip und Zonen-Blueprint über `InstallWeaponTransitionZones.ps1`
installiert und per Hash geprüft. Die echte Testmap enthält 88 statt 86 Akteuren;
beide neuen Felder wurden gespeichert, ohne die Benutzergeometrie zu verändern.

Schurki trat über normalen Login/Charakterauswahl dem Dedicated bei. Geladener
Charakter, Lebens-/Manawerte und belegte Skillleisten im HUD sichtbar. Die
Spielprüfung benutzte normale `AddMovementInput`-Bewegung mit Server-Movement,
keine Positionssprünge und keine direkten Kampf-RPCs. Beide Durchgänge wurden
durchlaufen: Stadt → erstes Feld, Halt und Umkehr innerhalb des Feldes,
Rückkehr über denselben Rand, erneuter Ausgang und Rückkehr durch das zweite Tor.
Die beobachtete Socketfolge war Becken → beide Hände → Becken → beide Hände →
Becken; beim Umkehren innerhalb des Feldes blieb die Befestigung unverändert.
Nach dem letzten Stillstand waren beide Dolche verstaut. Protokoll:
`tmp/weapon-zone-live-route.json` und Spiel-Log `WEAPON_ZONE_LIVE`.

Visuell betrachtet: Schurke in der Stadt mit hinteren Dolchen sowie Bewegung und
Umkehr im Tor. Die genaue Dolchneigung, Griffübergänge aller übrigen Waffenfamilien
und eine Mehrclient-Sichtabnahme bleiben gemeinsame Feinabstimmung. Reittierwechsel
wurden mangels angebundenem Reittiersystem nicht live geprüft.

Zusätzlich geprüft: Der ältere Gesamtfall `Celest.Animation.WeaponLocomotion`
meldet bei der Armbrust-Standpose einen Höhenversatz von Becken/Beinen. Derselbe
Fehler wurde isoliert mit dem vorher installierten Plugin reproduziert
(`tmp/weapon-zone-baseline-locomotion.log`, 20.11.2026). Dieser bestehende Fehler
bleibt separat offen; die neue Regression prüft gezielt die Draw-/Stow-Schicht
für Schurke, Abenteurer, Henker, Ritter, Bogen und Armbrust im laufenden Gang.
