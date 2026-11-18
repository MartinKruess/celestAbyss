# Slime-Gesichter: Vergleichstafel

Entwurf vom 18.11.2026. Auf ausdrücklichen Nutzerwunsch zunächst ausschließlich
in `/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev`; keine Laufzeitanbindung,
neuen Statusmechaniken oder Änderungen an Produktionsmaterialien.

Vereinbart: Normale wilde Slimes bleiben unabhängig vom Level gesichtslos.
Gezähmte Slimes bekommen ab Level 10 dauerhaft ein Gesicht. Spätere besondere
Boss-Slimes können separat gestaltet werden. Die Testmap zeigt deshalb
ausdrücklich einen wilden Level-50-Slime ohne Gesicht, ein Level-9-Pet ohne
Gesicht und ein Level-10-Pet mit Gesicht. Das sind fest eingestellte
Vergleichsmodelle, noch keine implementierten Gameplay-Regeln.

Vier Reihen zeigen Blue, Gift, Metall und Beeren/Wasser mit je vier Ausdrücken:
Friendly (normal), Angry (Kampf), Happy (kurze Freude) und Uncomfortable
(unwohl/abwehrend). Der unwohle Ausdruck soll später unter anderem nach einem
Kampf für einen noch aktiven Gifteffekt genutzt werden. Die Vorschau fügt
weder Vergiftung noch Gegengiftregeln hinzu. Die bisherigen acht separaten
Metall-Augen-/Irisobjekte sind in dieser Map entfernt. Der Metall-Kampfentwurf
zeigt die vorhandenen Kopfplatten zusammen mit dem Kampfblick.

Augen und Mund entstehen als Materialmasken auf der tatsächlichen Oberfläche.
Der lokale Positionsknoten schließt Shader-Offsets aus; dadurch bleibt das
Gesicht an der Körperoberfläche gebunden und folgt der vorhandenen WPO-Bewegung.
Freundlich zeigt offene Augen und ein kleines Lächeln, Kampf schräg geschnittene
Lider und einen entschlossenen Mund, Happy geschlossene Augenbögen und einen
offenen Mund, Uncomfortable abgesenkte Lider und einen kleinen welligen Mund.
Das Material des Auges ist beim Metallkörper weniger metallisch, damit sich
der Ausdruck vom Stahl abhebt. Die Augenfarbe ist ein eigener Entwurfsparameter:
blau bei Blue/Wasser, gelbgrün bei Gift und gedämpft bläulich bei Metall.

Eigene Master und Instanzen liegen unter `/Game/Creatures/Slimes/Lookdev/Faces`.
`SlimeFace.py` enthält den gemeinsamen Maskencode; `BuildSlimeFaceLookdev.py`
dupliziert die bestehenden Oberflächen und ergänzt die Tafel. Der Builder
setzt vorhandene Gift-/Wasser-Bläschen und Pigmente auch in den Vergleichsreihen
ein. Fünf lokale, schattenfreie Flächenlichter beleuchten nur den neuen
Vergleichsbereich. Bestehende Produktionsassets werden nicht überschrieben.
Nach einem Neuaufbau der Grund-, Metall- und Wasseransichten den Gesichts-
Builder zuletzt ausführen. Er entfernt nur seine eigene Tafel und die alten
Metall-Knopfaugen, bevor er die Vorschau neu aufstellt.

`VerifySlimeFaceLookdev.py` lädt die gespeicherte Map in einem frischen
Rendering-Editor. Die Prüfung umfasst 73 Actors, vier vollständige
Ausdrucksreihen, Sichtbarkeit der drei Wild-/Altersbeispiele, entfernte
Knopfaugen, erhaltene Einschlüsse und nichtleere Shaderstatistiken.
`-CaptureSlimeFaces` rendert zusätzlich die vier Familien und die Altersgrenze
einzeln über `CaptureSlimeFaceLookdev.py`. Bilder und Prüfnachweise liegen unter
`output/slime-face-lookdev`. Die bestehenden Vergleichsprüfer unterscheiden
die neue Tafel von den ursprünglichen Kontrollmodellen.

Die Mapprüfung und die Bildprüfung ersetzen keine gemeinsame gestalterische
Abnahme oder GPU-Zeitmessung. Gameplay-/Backendtests wurden für diese reine
Vorschau nicht erneut ausgeführt. Der bekannte letzte Backendstand bleibt
763/765 mit den bestehenden Fehlern zu Butcher-Skill 14 und Schmetterschlag.

Abschlussprüfung: Die gespeicherte Tafel wurde im frischen Rendering-Editor
geprüft; alle vier Master kompilieren mit nichtleeren Shaderstatistiken.
33 neue Materialassets und die Map sind zwischen Spielprojekt und Repository
per SHA-256 identisch; die vorhandenen Prototype-, Gift-, Metall- und Wasser-
Assetdateien sind unverändert. Die explizite Kartenprüfung meldet 0 Fehler
und die sechs bestehenden Bounds-Warnungen der ursprünglichen Vergleichsslimes.
Die fünf Nahansichten sind weder leer noch vollständig schwarz/weiß. Wegen
des dunklen Hintergrunds bleiben fünf Belichtungs- und drei Schwarzanteil-
Warnungen in der automatischen Bildprüfung offen. Die neue Tafel ist mit
Abstand zwischen den Reihen aufgestellt, damit kein anderes Modell im
Vordergrund die betrachteten Gesichter verdeckt. Der Editor bleibt mit Blick
auf die Blue-Ausdrucksreihe geöffnet.
