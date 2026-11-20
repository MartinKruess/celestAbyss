# Trainingsplatz – 20.11.2026

Die Benutzergeometrie bleibt erhalten. Der zusätzliche Platz liegt auf `Floor3`
(X etwa -4410 bis -410, Y etwa 460 bis 4460). Sein Stadtzugang führt über die
Rampe bei X=-1550, Y=1950. Ein drittes Waffen-Übergangsfeld zeigt mit lokalem +X
nach Welt-+Y zum Trainingsgebiet; je ein Meter vor/hinter der Mauer, 6,2 m breit
und ausreichend hoch für die Rampe. Platzierung über `PlaceWeaponTransitionZones.py`.

Verbindliche Positionen stehen in `data/dev-map-layout.json`; der Generator
`scripts/buildDevMapConfig.js` schreibt daraus die native Konfiguration.

- Sechs AoE-Ziele als kompakte Gruppe um (-3500,3500), 1,4 m Kreisradius.
  Zielabstände bleiben getrennt und innerhalb 3,5 m voneinander.
- Zwei einzelne DPS-Ziele bei (-3500,1300) und (-1100,2700), mit Abstand zur Gruppe.
- Ein zwei Meter großer Schadensblock bei (-1100,3700).

Die bisherigen vier DPS-/Gruppenziele in der Stadt entfallen. Alle neun Ziele
verwenden weiterhin die vorhandene unzerstörbare Trainingsausführung und getrennte
DPS-Zähler. Der Block leitet seine Darstellung auf Server und Client aus der
bereits replizierten Testziel-Identität ab; keine neuen Katalog- oder Replikationsfelder.
Monsterarena, NPCs, Ressourcen und Gegnerwerte werden nicht verändert. Weitere
Arena-/Monsteranimations-/PvP-Flächen bleiben Ideen und sind hier nicht eingerichtet.

Waffenfehler: Bei sofortigen Skills kann die serverseitige Aktion abgeschlossen
sein, bevor `BowPresentation` jemals Fight repliziert. Deshalb hält die bestätigte
Skillmontage nun die Waffen während ihrer gesamten Bewegung/Rückkehr in der Hand.
Danach läuft die normale Rückkehr zum Gebietsstatus, einschließlich animiertem
Verstauen in der Stadt. Der reine Zielwechsel über einen Gebietsrand wird dadurch
nicht erneut gestartet; Trefferzeit, Schaden und Castzeit bleiben hiervon unabhängig.

Vorläufige Nachweise dieses Featurestands: fünf Layout-/Bestandstests, alle 44
nativen Freigabegruppen und 14 HTTP-Tests mit 29 Anfragen bestanden. Normaler
Dedicated-Beitritt, reale Zielplatzierung, Angriff und Rampenübergang werden nach
Installation separat geprüft und ergänzt.
