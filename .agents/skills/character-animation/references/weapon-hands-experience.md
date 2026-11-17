# Waffen, Hände und Spielpose: konkrete Erfahrungen

Stand: 06.11.2026. Dokumentierte Arbeitsergebnisse, keine pauschale Freigabe aller Waffenposen. Hauptquelle: `docs/frontend-level.md`, Abschnitte 02.–05.11.; ältere Zwischenstände dort im Zusammenhang lesen.

## Rittergriff und Nutzerkorrekturen

- Die automatische Griffschließung wurde als deformiert verworfen. `unreal/RestoreKnightOpenHands.py` übernahm vollständige lokale Fingerketten einschließlich Mittelhandknochen aus dem tatsächlich gebundenen Idle-Clip. Handgelenke, Arme, Körper und Waffendocks blieben erhalten. Das stellte eine saubere Ausgangspose her, keinen fertigen Griff.
- Nutzer-Docks: `unreal/AnimationWork/Knight/Review-20261103/weapon-docks-user-20261104.json`. Weitere Zustandskorrekturen und Zuordnung im selben Ordner prüfen; die Datei ist ein gesicherter Zwischenstand, kein universeller Sockettransform.
- `unreal/AdjustKnightPrepareAndPalm.py`: Prepare behielt die vom Nutzer ausgerichtete pelvis-Schwertbefestigung und entspannte rechte Armhaltung. Ready/Fight richteten den Griff an Handinnenfläche/Handlandmarken aus; Finger blieben zunächst offen.
- Die manuell bearbeitete Ready-Hand war anfangs nur sichtbar modifiziert. Erst +Key bei Frame 0 und Speichern übernahmen die Pose in `A_Knight_Ready_GripReview`; anschließend den Vorschauclip erneut auswerten. Nicht blind jeden Frame oder jede Ebene backen.
- `unreal/RefineKnightFourFingerGrip.py` korrigierte nur zwölf rechte Tracks von Zeige-, Mittel-, Ring- und Kleinfinger in Ready/Fight. Fight übernahm die Ready-Fingerrotationen; Daumen und Handgelenk blieben zustandsspezifisch. Bearbeitete additive Transformkurven wurden nach Backen entfernt, andere Kurven und Thumb-Layer erhalten.
- Bericht: `unreal/AnimationWork/Knight/four-finger-refine-20261104.json`. Dort unter 0,05 Grad Abweichung für erhaltene Daumen-/Handgelenkrotationen; das ist ein Erhaltungsnachweis, keine vollständige Kollisionsabnahme. Die damaligen kleinen Winkelkorrekturen sind keine neuen Rig-Grenzen.

## Stand und Locomotion

Bei der Ritteranbindung fror das Überlagern ganzer Stand-Armketten die Laufarme ein; Prepare beim Loslaufen verstaute ungewollt das Schwert. Korrektur erhielt in Bewegung/Fallen Schlüsselbein, Oberarm, Unterarm und Handgelenk aus der Locomotion, nur Fingergriff bei gezogenen Waffen blieb. Kein Ziel → Idle, Ziel → Ready, aktive Aktion → Fight war die konkrete Ritterkorrektur, keine Vorgabe für jede neue Waffe. Die vier Standclips und Docks wurden dafür nicht umgebaut. Knie-/Höhenübergangs- und Mehrclientabnahme waren dadurch nicht vollständig belegt.

Beim Bogen muss auch die gesamte Bogen-Sehnen-Ebene zum Rücken passen; eine richtige Längsachse allein genügt nicht. Akzeptierte Prepare-/Fight-Arbeitsstände: `unreal/AnimationWork/Bow/Accepted-20261102/README.md`. Deren damalige Grenzen, insbesondere Fingerfreigabe/Projektilstart, vor Wiederverwendung lesen.

## Root und IK als getrennte Fehlerquellen

- Ritter-Autoattack: `unreal/FixKnightAutoAttackFootMarkers.py`, Sicherung/Bericht unter `unreal/AnimationWork/Knight/AutoAttackFootIK-20261105`. Bis rund 99 cm Markerfehler wurden durch ausschließliches Synchronisieren von `ik_foot_l/r` behoben; Körper-/Timingtracks blieben erhalten. Der Nutzer bestätigte danach den behobenen Beinfehler.
- Verbleibende Vorwärtsbewegung separat behoben: `unreal/FixKnightAutoAttackInPlace.py`, Bericht `unreal/AnimationWork/Knight/autoattack-in-place.json`. Horizontale Root-Fahrt von rund 210 cm auf null; Root-Höhe und übrige lokale Knochenpositionen erhalten. Das ist keine Freigabe, Root-Bewegung aller Clips zu entfernen. Gemeinsame Sichtabnahme dieser zweiten Korrektur war im Bericht offen.
- Armbrust-Bodenversatz entstand durch verschiedene Root-/Beckenräume in Idle und Fire. Root ins Becken falten und horizontale Fahrt gesondert behandeln war die damalige Laufzeitkorrektur; akzeptierte Clips wurden nicht umgebaut.
- Bei Ausweichrollen wurde ausdrücklich die Originalbewegung verlangt. Die konkrete Rollentscheidung und ihre spätere Integration gezielt prüfen, statt den Ritter-In-place-Fix zu übertragen.

## Sichtprüfung für die nächste Waffe

Zuerst gespeicherte Grundpose mit tatsächlicher Waffe, dann Griffnahaufnahmen, Übergänge und Spieltempo prüfen. Front/Seite/Draufsicht zeigen unterschiedliche Fehler. Berichten, ob nur Pose, Knochen-/Markerwerte, gespeicherte Zuordnung oder tatsächliche Spielbewegung geprüft wurde. Persönliche Abnahme nur übernehmen, wenn sie für genau diesen Stand und Umfang dokumentiert ist.
