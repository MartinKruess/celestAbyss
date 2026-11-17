# Testbogen für Skillanimationen

Arbeitsentwurf, kein fertiges Ausrüstungsmodell. Jäger/Archer erhalten ein lokales Sichtmodell mit vier Zuständen: Idle am Rücken, Ready gesenkt in der Hand, Prepare und Fight als erste Halteposen. Der vollständige Schusszyklus ist noch nicht ausgearbeitet.

Verbindlicher Unreal-Ort: `/Game/Combat/Weapons/Bows/Prototype/BP_PrototypeBow`.
Separate Modellübersicht: `/Game/Combat/Previews/L_PrototypeBow`.

- Standardhöhe 160 cm; skalierbare Maße 80–220 cm.
- Bogenkörper mit Holzmaterial und gewickeltem Ledergriff; einfacher parametrischer Prototyp.
- Zwei getrennte Sehnenabschnitte verbinden die Spitzen mit dem beweglichen Zugpunkt. Beim Ziehen biegen sich die Wurfarme; die Sehnenlänge bleibt konstant. Die Bogenverformung ist eine visuelle Näherung, keine physikalische Simulation.
- `DrawAmount`: 0 bis 1; `StringTint` und `StringGlow` steuern die austauschbare Sehnendarstellung. Blau und Grün sind Vorschauvarianten; Feuer-/Blitzpartikel sind noch nicht gebaut.
- Lokale Achsen: +X Schussrichtung, +Z oben. Linke Bogenhand am festen `Grip_LeftHand`, rechte Stütz-/Gestenhand am festen `Support_RightHand`. `String_Pull` ist der bewegliche Ansatz für rechte Zughand und Pfeilende. Weitere Anker: `String_Top`, `String_Bottom`, `Arrow_Rest`.
- Die beiden Handanker sind Komponenten am Bogen, noch keine fertigen Handposen oder IK-Bindungen. Ausrichtung und Fingergriff werden mit der Charakteranimation abgestimmt.

Erzeugung: `unreal/BuildPrototypeBow.py`, Installation mit Sicherung: `unreal/InstallPrototypeBow.ps1`, Vorschau: `unreal/PreviewPrototypeBow.py`. Native Gruppe `Celest.Weapon.PrototypeBow` prüft konstante Sehnenlänge bei drei Größen und drei Zugzuständen, getrennte Handanker und Begrenzung des Zugwegs.

Nächster Schritt: linke Griffpose verfeinern, rechte Hand samt Fingerhaltung an Stütz- und Zugpunkt abstimmen, danach Greifen/Spannen/Loslassen nach der Nutzerreferenz. Die abgenommenen Ahnen bleiben erhalten. Gewünschter späterer Ablauf: Die Bufflaufzeit beginnt erst mit dem gemeinsamen blauen Eröffnungsschuss und den ersten Portalpfeilen; diese Änderung ist hier noch nicht umgesetzt.

Sichtprüfung im installierten Spielprojekt: neutrale Sehne, vollständig gespannte blaue Sehne und teilweise gespannte grüne Sehne in der separaten Vorschau geöffnet und betrachtet. Modell-/Anschlussentwurf vorhanden; Nutzerabnahme und Handanbindung stehen aus.

Jäger-Anbindung: `CelestCharacter.cpp` hängt genau einen lokalen Testbogen an `hand_l` mit Handflächenversatz an. Der Dedicated erzeugt dafür keinen zusätzlichen Actor; Waffenwerte und Ausführungsdaten werden nicht verändert. Sichtbarkeit folgt der Figur, beim Charakterende wird der Bogen entfernt. Native Prüfung für linken Handanschluss, fehlende Duplikate und Ausschluss anderer Klassen sowie Hunter.Effects und SmoothFacing bestanden (`tmp/hunter-bow-native.log`). Normaler Beitritt mit Jürgen zum Dedicated, Werte/Skillkatalog/HUD geladen und Bogen an der linken Hand sichtbar geprüft. Nutzer beurteilt die Griffausrichtung noch selbst. Installation: `unreal/InstallHunterBow.ps1`.


Stand 01.11.2026: Rücken-/Handwechsel direkt ohne Greifanimation umgesetzt. `Bow_BackAnchor` folgt `spine_03` mit zunächst 24 cm Abstand hinter der Figur; `Quiver_BackAnchor` ist als separater Anschluss vorbereitet, ein Köchermodell fehlt noch. Die Startposition ist auf Quinn abgestimmt und muss später mit Kleidung geprüft werden.

Der Dedicated setzt `BowPresentation` (uint8, 0–3); die Clients verwenden ausschließlich diesen Sichtzustand für Bogenanschluss und Oberkörperpose. Keine zusätzlichen Berechnungsdaten im Skillkatalog. Zielauswahl hält Ready; Zielverlust, eingehender Schaden und Kampfaktivität setzen zunächst fünf Sekunden Bereitschaft. Laufende Autoattack/Casts verwenden Prepare, ausgelöste Pfeile kurz Fight. Bestehende Montagen haben Vorrang. Die Armposen überblenden weich; Beine und vorhandene Laufanimation bleiben erhalten.

Drei neue, getrennte Entwürfe: `/Game/Combat/Animations/Bow/Drafts/A_BowReady_Draft`, `A_BowPrepare_Draft`, `A_BowFight_Draft`. Erzeugung `unreal/BuildHunterBowPoses.py`, separate Übersicht `/Game/Combat/Previews/L_HunterBowStates` über `unreal/PreviewHunterBowStates.py`. Front, Seite und Draufsicht der Halteposen betrachtet. Keine gestalterische Nutzerabnahme; Fingergriff, Körpergewicht, kontinuierliches Nocken/Spannen/Loslassen sowie Kopplung von Release, Sehne und Projektil sind noch offen. Aktuelle Fight-Haltung ersetzt keinen fertigen Schussablauf.

Build erfolgreich. `unreal/TestHunterBowStates.ps1` prüft PrototypeBow, Hunter.Effects, SmoothFacing, Stealth (einschließlich aller Klassenkataloge) und Breathing.Profiles; im Spielprojekt zusätzlich Breathing.Rig, alle bestanden. Installation mit Sicherung und Hashabgleich: `unreal/InstallHunterBowStates.ps1`. Normaler Dedicated-Beitritt mit Jürgen, geladenen Werten, 32 Skills und HUD erneut geprüft; Rückenposition und Wechsel zur gesenkten Handpose bei Zielauswahl live gesehen. Vollständige Übergangsabnahme mit Nutzer bleibt offen.

Live zusätzlich geprüft: Ziel per Tab gewählt, gesenkte Handhaltung nach Überblendung sichtbar; Angriff ausgelöst, Ziel mit Escape gelöst und verzögerte Rückkehr auf den Rücken sichtbar. Fight-Release wurde dabei nicht frameweise abgenommen.

Nutzerfeedback: erster Zustandsablauf gefällt, Feinarbeit bleibt offen. Rückenbogen stand mit seiner Ebene senkrecht vom Rücken ab; am 01.11. auf flache Rückenebene gedreht (lokal Yaw 90°, Pitch 25°). Bogen und Sehne bleiben als vollständiger Actor zusammen. Gleiche Orientierung in der Vier-Posen-Vorschau. Build und native Bogen-/Hunter-/Breathing-/Replikationsprüfungen bestanden.
