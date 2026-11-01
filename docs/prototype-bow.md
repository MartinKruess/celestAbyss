# Testbogen für Skillanimationen

Arbeitsentwurf, kein fertiges Ausrüstungsmodell. Jäger/Archer erhalten den Bogen als lokales Sichtmodell an der linken Hand; Skill- und Spannanimationen sind noch nicht angebunden.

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
