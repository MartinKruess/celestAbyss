# Neue Animationskandidaten vom 29. Oktober 2026

14 FBX-Dateien aus `C:/Users/Nitram-PC/Downloads/animations` mit 174 vorhandenen AnimSequence-Assets verglichen. Kein Treffer nach gespeichertem Importdateinamen oder verfügbarer identischer Quelldatei. Das belegt neue Importquellen, keine mathematische Einzigartigkeit jeder Bewegung. Die bereits verwendeten Wizard-/Mannequin-Todesclips sind andere Quellen.

Die Originale liegen unverändert mit SHA256-Manifest unter `unreal/ArtSource/Animations/Downloads20261029`. Import und Retargeting erfolgten ausschließlich im getrennten Prüfprojekt `tmp/DownloadedAnimationReview`. Alle 14 Quinn-Kandidaten wurden anschließend in die Repository-Bibliothek `/Game/Combat/Animations/Candidates/Mixamo20261029` übernommen. Kein bestehender Clip ersetzt, kein Gameplay gebunden, nichts ins laufende Projekt installiert oder neu gestartet.

Abschlussprüfung im Repository-Host bestanden: alle 14 Assets laden, Ziel-Skelett passt zu Quinn, Quellhashes und Dauer stimmen, Abtastung liegt bei 60 fps (`tmp/downloaded-animation-validation.json`). Skelett und Vorschauabhängigkeiten wurden ausdrücklich mit aufgenommen; eine anfängliche reine Clipmigration war dafür nicht ausreichend. Die Sichtung ist ein Kandidatenvergleich, keine abschließende Gameplayfreigabe.

| Datei | Dauer | Erste Sichtung / Einsatzidee |
| --- | ---: | --- |
| Catwalk Walk Forward HighKnees | 1,23 s | Betontes Gehen mit angehobenen Knien; eher Bewegungsvorrat als erster Kampfkandidat. |
| Corkscrew Kip Up | 2,77 s | Fall-/Bodenphase und akrobatisches Aufrichten mit Drehung; spätere Aufsteh-/Ausweichbewegung. |
| death | 3,60 s | Längeres Einknicken über die Knie bis zur Liegepose; alternative Todesbewegung, keine automatische Ablösung des aktuellen Clips. |
| Dual Weapon Combo | 3,63 s | Mehrere Schlagphasen mit Körperdrehung und Schrittwechseln; interessanter Doppelwaffen-Kandidat. Treffer und Waffengriff separat abstimmen. |
| Falling Back Death | 2,18 s | Rückwärtsfall mit seitlicher Endlage. Bodenlage und Blend noch abstimmen. |
| Flying Back Death | 3,02 s | Deutliches rückwärtiges Abheben und Zusammenfallen; eher heftiger Rückstoß/Todesvariante. |
| Front Flip | 1,67 s | Akrobatischer Überschlag; Absprung, Flug, Landung und Kollisionsbewegung benötigen eigene Integration. |
| roll_forward | 1,78 s | Kompakte Rolle aus bereits dynamischer Startpose; Eintritt nicht unmittelbar aus neutralem Idle. |
| rotier_schlag | 1,73 s | Drehattacke mit deutlicher Richtungsänderung und Standwechsel; erster Kandidat für einen Rundumschlag. Noch keine Freigabe als fertiger Sturm der Wut. |
| Run To Flip | 2,23 s | Übergang vom Anlauf in einen Salto und zurück zum Stand. |
| Stand To Roll | 2,37 s | Vorbereitung aus dem Stand, Rolle, Aufrichten; geeigneterer Idle-Einstieg als roll_forward. |
| Standing 2H Cast Spell 01 | 2,17 s | Armheben, tiefe Sammelphase und erneute Armhebung; alternative Zaubergeste, vorhandene abgestimmte Wind-/Orb-Clips bleiben erhalten. |
| Sword And Shield Attack | 2,32 s | Sprung mit beidseitig über den Kopf geführten Armen und tiefer Landung; kein gewöhnlicher stehender Standardschlag. |
| Sword And Shield Slash | 2,43 s | Gedrehter Sprungschlag mit ausgeprägter Landung; zweite Schild-/Schwertangriffsvariante. |

Sichtung: sechs gerenderte Phasen je Clip (0/20/40/60/80/Ende), für fünf Kampfkandidaten zusätzlich zwei Seitenphasen und Draufsicht. 99 Screenshots, 14 beschriftete Übersichten unter `tmp/downloaded-animation-sheets`. Keine lückenlose frameweise Anatomie-, Mesh-Kollisions-, Waffen- oder Fußkontaktprüfung behaupten. Die gezeigten Körperposen enthalten keine Waffen; Fingergriff, Bodenabstand und Capsule-/Root-Bewegung bleiben vor Gameplayanschluss zu prüfen. Überschläge und Rollen brauchen eigene Bewegungs-/Kollisionsregeln, keine Übertragung der stehenden Zauberregeln.

Technik: Die FBX enthalten neben `mixamo.com` auch einen Modell-Take `Take 001`. Nur den eigentlichen Mixamo-Downloadtake als Kandidaten verwenden. Automatische Unreal-Abtastung ergab bei vier Quellen 420 bzw. 1.920 fps; Kandidaten stattdessen mit expliziten 60 fps importiert, gleiche Dauer, Originale unverändert. Explizite Poseauswertung verhindert Referenzpose statt Animation in unbeaufsichtigten Screenshots. Neutrales Vorschaumaterial und zwei Richtungslichter dienen nur der Lesbarkeit und verändern keine Mesh-Assets.

Werkzeuge: `AuditDownloadedAnimations.py`, `StageDownloadedAnimationReview.py`, `ImportDownloadedAnimations.py`, `RetargetDownloadedAnimations.py`, `ReviewDownloadedAnimations.py`, `ArchiveDownloadedAnimationCandidates.py`, `ValidateDownloadedAnimationCandidates.py`, jeweils unter `unreal/`; Bildübersichten über `scripts/renderDownloadedAnimationReview.py`. Audit-/Import-/Retarget-/Sichtberichte unter `tmp/downloaded-animation-*.json`. Neue staging-spezifische Namen sind bewusst getrennt; Skripte verweigern das Überschreiben früherer Kandidaten.

## Nutzerentscheidung: Rollen-Vorlage (02.11.2026)

Stand To Roll ist die ausgewählte Bewegungsvorlage sowohl für den Gebundenen Schuss (#53) als auch für die Ausweichrolle. roll_forward, Front Flip und Run To Flip wurden für diesen Zweck verworfen; ihre Originalassets bleiben erhalten. Die gemeinsame Vorlage bedeutet noch keine Freigabe des aktuellen Gameplaytempos oder der Übergänge: Der Nutzer bemängelt die langsame, unnatürlich wirkende aktuelle Einbindung beim Gebundenen Schuss. Dessen vorhandener In-place-Ableger basiert bereits auf Stand To Roll. Keine neue Vorlage suchen oder die Entscheidung erneut abfragen. Tempo, Weg, Bodenkontakt und Ein-/Ausblendung separat prüfen; die früher genannten zwei Meter waren eine grobe Nutzerschätzung, keine zwingende gestalterische Vorgabe. Die Zuordnung zur Ausweichrolle ist hier dokumentiert, noch nicht neu implementiert.


### Aktualisierung 02.11.2026: Umsetzung nach Mechanikwechsel

Die oben festgehaltene Zuordnung zum Gebundenen Schuss ist überholt: #53 verwendet jetzt zwei gleichzeitige Pfeile mit Bodenleine und keine Rolle. Stand To Roll ist für Ausweichrolle #14 eingebunden, mit kamerarelativem WASD und Drehung in Bewegungsrichtung. Zwei Meter und eine Sekunde sind der erste Spielteststand, keine abschließende Freigabe. Details und Prüfnachweise: [Gebundener Schuss und Ausweichrolle](bound-shot-ground-tether.md).


Nach erneuter Nutzerkorrektur wird die Ausweichrolle jetzt direkt aus A_Mixamo_Stand_To_Roll mit Originaldauer und Originalbahn ausgef�hrt. Der fr�here In-place-/2-Meter-/1-Sekunde-Teststand ist abgelehnt und ersetzt. Original-UAsset unver�ndert ins Spielprojekt �bernommen. Gameplay-Sichtabnahme dieses neuen Stands noch offen.
