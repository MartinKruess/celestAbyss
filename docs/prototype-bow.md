# Testbogen für Skillanimationen

Arbeitsentwurf, kein fertiges Ausrüstungsmodell und noch keine Charakter-/Skillanbindung.

Verbindlicher Unreal-Ort: `/Game/Combat/Weapons/Bows/Prototype/BP_PrototypeBow`.
Separate Modellübersicht: `/Game/Combat/Previews/L_PrototypeBow`.

- Standardhöhe 160 cm; skalierbare Maße 80–220 cm.
- Bogenkörper mit Holzmaterial und gewickeltem Ledergriff; einfacher parametrischer Prototyp.
- Zwei getrennte Sehnenabschnitte verbinden die Spitzen mit dem beweglichen Zugpunkt. Beim Ziehen biegen sich die Wurfarme; die Sehnenlänge bleibt konstant. Die Bogenverformung ist eine visuelle Näherung, keine physikalische Simulation.
- `DrawAmount`: 0 bis 1; `StringTint` und `StringGlow` steuern die austauschbare Sehnendarstellung. Blau und Grün sind Vorschauvarianten; Feuer-/Blitzpartikel sind noch nicht gebaut.
- Lokale Achsen: +X Schussrichtung, +Z oben. Linke Bogenhand am festen `Grip_LeftHand`, rechte Stütz-/Gestenhand am festen `Support_RightHand`. `String_Pull` ist der bewegliche Ansatz für rechte Zughand und Pfeilende. Weitere Anker: `String_Top`, `String_Bottom`, `Arrow_Rest`.
- Die beiden Handanker sind Komponenten am Bogen, noch keine fertigen Handposen oder IK-Bindungen. Ausrichtung und Fingergriff werden mit der Charakteranimation abgestimmt.

Erzeugung: `unreal/BuildPrototypeBow.py`, Installation mit Sicherung: `unreal/InstallPrototypeBow.ps1`, Vorschau: `unreal/PreviewPrototypeBow.py`. Native Gruppe `Celest.Weapon.PrototypeBow` prüft konstante Sehnenlänge bei drei Größen und drei Zugzuständen, getrennte Handanker und Begrenzung des Zugwegs.

Nächster Schritt: Bogen in die linke Hand einpassen, rechte Hand samt Fingerhaltung an Stütz- und Zugpunkt abstimmen, danach Greifen/Spannen/Loslassen nach der Nutzerreferenz. Die abgenommenen Ahnen bleiben erhalten. Gewünschter späterer Ablauf: Die Bufflaufzeit beginnt erst mit dem gemeinsamen blauen Eröffnungsschuss und den ersten Portalpfeilen; diese Änderung ist hier noch nicht umgesetzt.

Sichtprüfung im installierten Spielprojekt: neutrale Sehne, vollständig gespannte blaue Sehne und teilweise gespannte grüne Sehne in der separaten Vorschau geöffnet und betrachtet. Modell-/Anschlussentwurf vorhanden; Nutzerabnahme und Handanbindung stehen aus.
