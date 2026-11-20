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

Nachweise des installierten Integrationsstands: fünf Layout-/Bestandstests,
17 gezielte Backendtests, alle 45 nativen Freigabegruppen und 14 HTTP-Tests mit
29 Anfragen bestanden. Build und Freigaben stehen in
`tmp/training-rogue-{build,combat,http}.log`. Der bereits zuvor isoliert belegte
Armbrust-Standhöhenfehler im älteren Gesamtfall bleibt separat offen; siehe
`docs/weapon-transition-zones.md`.

Das Plugin wurde über den freigegebenen Installer installiert (19 Dateien,
Sicherung `Saved/CombatReuseBackup/20261120-133807-393`). Der Backend-Neustart
lädt zusätzlich die ausführbaren Brecher-des-Lichts-Ränge. Die Benutzer-Map wurde
vor der Platzierung einschließlich externer Actor-Pakete gesichert und mit allen
drei Übergangsfeldern gespeichert (89 Editor-Actors).

Live geprüft am lokalen Dedicated mit normalem Schurki-Beitritt, geladenem Pawn,
2836 HP, 3037 MP und vorhandener Skillleiste. Auf dem Client stehen die neun
Trainingsziele an den vorgesehenen Positionen; der große Block hat Maßstab 2.
Der normale Laufweg mit `AddMovementInput` über die Trainingsrampe prüfte Halt,
Umkehr innerhalb des Feldes, Rückkehr in die Stadt und erneuten Ausgang. Die
beobachtete Befestigung wechselte Becken → Hände → Becken → Hände und blieb bei
der inneren Umkehr an den Händen. Abschluss am einzelnen DPS-Ziel mit gezogenen
Dolchen. Protokoll: `tmp/training-yard-live-route.json`.

Brecher des Lichts wurde dort über die echte Skilltaste 4 ausgelöst: sichtbare
Angriffsbewegung, Kontakte 1/2 auf dem Dedicated mit 763,60/1374,48 Schaden,
erster normal und zweiter kritisch, einmalige Manazahlung und sichtbarer Cooldown.
Kontakt- und Vorbereitungsanbindung siehe `docs/sword-animation-selection.md`.
Die abschließende Live-Kontaktsichtung von Schattenschlag #92 ist noch offen;
die native Zeitachsen-/Tarnungsprüfung ist bestanden. Während der Prüfung
übernahm der Benutzer wieder die Spielsteuerung; die laufende Sitzung blieb offen.
