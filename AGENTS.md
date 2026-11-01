# Projektspezifische Skills

## Animationen

Bei Arbeiten an Charakteranimationen, Posen, Bewegungsbahnen, Retargeting oder der Abstimmung von Animation und Zaubereffekt zuerst [den Animations-Skill](.agents/skills/character-animation/SKILL.md) lesen und anwenden.

Der Skill enthält die gemeinsam erarbeiteten Bewegungsregeln und den aktuellen Erfahrungsschatz dieses Projekts. Er wird nach tatsächlich durchgeführten und besprochenen Animationsarbeiten gezielt erweitert. Seine bisherigen Beispiele betreffen vor allem stehende humanoide Zauberbewegungen; daraus keine fertigen Regeln für Rollen, Saltos, Sprünge oder andere Körperformen ableiten.

Eine allgemeine Diskussion über Animationen allein beauftragt keine Änderung an Assets. Bereits abgestimmte Animationen und Teilabschnitte bei neuen Entwürfen erhalten.

## Dedicated Server und Clientreplikation

Mit „serverseitiger Kampfausführung“ ist der Unreal Dedicated Server gemeint, nicht der Backend-Node-Server. Der Dedicated entscheidet verbindlich über Treffer, Schaden, Heilung, Statuswirkungen, Zielauswahl, Ressourcen und Cooldowns. Das Backend verwaltet Definitionen und Persistenz; der Client übermittelt Eingaben und stellt den bestätigten Spielzustand dar. Vorhandene Clientvorhersage darf diese Zuständigkeit nicht ersetzen.

Neue Skill- und Kampffelder standardmäßig als reine Ausführungsdaten auf dem Dedicated behandeln. In replizierten Structs solche Felder ausdrücklich von der Replikation ausschließen (bei FCelestProjectileRank: UPROPERTY(NotReplicated)). Die vollständigen Berechnungsdaten und Regeln müssen dem Dedicated weiterhin zur Verfügung stehen.

Ein Feld nur dann an den Client replizieren, wenn ein konkreter Clientverbraucher für Eingabe, Vorhersage oder Anzeige benannt werden kann. Dafür die kleinste benötigte Darstellung übertragen: beispielsweise Ergebniszustände, aktuelle Werte, Laufzeiten oder aufbereitete Tooltipdaten statt sämtlicher Ausführungswerte aller Skillstufen. Neue Mechaniken dürfen nicht automatisch den gesamten Katalog als replizierte Ausführungsdaten vergrößern.

Bei Änderungen an replizierten Skillstructs die vollständige Feldliste gegen den Replikationsvertrag prüfen. Für FCelestProjectileRank besteht dafür bereits eine Reflection-Regression in Private/Tests/CelestDebuffTests.cpp; neue Felder müssen ausdrücklich zugeordnet werden. Ein größeres Paketlimit ersetzt diese Prüfung nicht.

Die Kataloggröße für alle Klassen prüfen, nicht nur für den zuletzt gestarteten Charakter. Die native Gruppe Celest.Skills.Stealth serialisiert dafür die vollständigen 13 Klassenkataloge mit Unreals FRepLayout und verlangt unter 48.000 Byte je Katalog als Reserve für den übrigen PlayerState. Reflection-Prüfungen decken auch MovementBuffRank und Dedicated-only-Katalogfelder ab. Der normale Charakterbeitritt bleibt zusätzlich erforderlich.

Nach Änderungen an Replikation oder Charakterinitialisierung reicht ein erfolgreicher Build, ein offener Serverport oder die Charakterauswahl nicht als Abschlussnachweis. Den normalen Charakterbeitritt zum Dedicated prüfen, einschließlich geladenem Charakter, Werten, Skillkatalog und HUD. Nicht durchgeführte Live-Prüfungen ausdrücklich als offen nennen.
