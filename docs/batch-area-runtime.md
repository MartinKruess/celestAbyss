# Gemeinsamer Flächen-Runtime-Batch

Stand: 1. November 2026. Gemeinsamer Build erfolgreich, 40 gezielte JavaScript-Tests und 33 native Testgruppen bestanden. 94 Dateien mit Sicherung installiert und per Hash geprüft. Normaler Login und vollständiger Dedicated-Beitritt für Herby, Lumi, Heili, Schurki, Jürgen und Tanky erfolgreich. Der Editor ist geschlossen.

## Ausführung

`services/areaExecution.js` erzeugt aus aufgelösten Skillstufen strukturierte Trefferpläne. Der normale Skillkatalog überträgt diese vom Backend zum Dedicated. `CelestBatchArea` validiert den Plan und führt ihn auf dem Dedicated aus. Die vollständigen Pläne sind `NotReplicated`; der Client erhält keine zusätzlichen Ausführungsdaten je Skillstufe.

Kosten und Cooldown werden nach erfolgreichem Cast einmal bezahlt/gestartet. Treffer verwenden `BuildAttack`, Skillmodifikatoren und `TakeDamage` einschließlich der vorhandenen Treffer-, Krit-, Block- und Verteidigungsberechnungen. Pro Tick wird die aktuelle Gegnerbelegung abgefragt. Stationäre Flächen speichern ihren Entstehungsort. Der Zyklon verfolgt das ursprüngliche Ziel mit 90 Prozent normaler Laufgeschwindigkeit.

Abgedeckt: Astralkörper, Ätherregen, Elektrisches Feld, Erlösendes Feld, Feuer der Verdammten, Geladener Nebel, Infernal Zyklon, Schrei der Unterwelt, Sprungschlag, Sturm des Feuers, Tobender Sturm, Vakuumimpuls, Göttliche Nova, Dämonische Schockwelle, Meteoritenschauer, Frostschauer, Felsensalve und Erdsäule.

Vakuumimpuls zieht Kreaturen in drei konzentrischen Sogzonen. Bis 1,2 m gelten 110 % Zugtempo, bis 2,8 m 100 % und bis zum Außenradius von 4 m 90 %. Vom Boden aus folgt der Zug dem Gelände zur Mitte. In der Luft zieht er zugleich zur Mitte und nach unten. Die Höhengrenze von 4 m gilt einschließlich und wird von der Unterkante der Kreaturenkollision bis zum Gelände direkt darunter gemessen. Der Sog verwendet die vorhandene Kreaturenzielauswahl mit Bossimmunität.

Für Sturm der Wut, Wutexplosion und Seelenplage werden die Schadens-/Flächenpläne ebenfalls erzeugt. Aktivierung bleibt bis zum vereinbarten Sonderressourcenanschluss gesperrt, damit fehlende Wut- oder Seelenkosten nicht zu kostenlosen Angriffen führen. Aurora Wellen nutzt seit dem 29. November denselben Ausführungspfad. Die vorläufige Abstimmung für die Sichtprüfung steht in `local-unreal-start.md`.

## Vereinbarte spätere Arbeit

- Gruppenmitglieder-Erkennung und Gruppenempfänger bleiben im Gruppen-System. Ätherregen zählt derzeit den Anwender, wenn er im Feld steht, als einen eigenen Gruppenplatz und heilt ihn aus dem tatsächlich verursachten Gesamtschaden. Erlösendes Feld kann seinen M-Angriffsbonus bereits dem Anwender im Feld geben; fremde Spieler werden nicht pauschal als eigene Gruppe behandelt.
- Wut-/Seelenverbrauch und Seelengewinn folgen im Ressourcen-Schritt.
- Finale Animationen und Zaubereffekte sind keine Voraussetzung für die mechanische Ausführung. Felssalve verwendet vorläufige Trefferabstände 0/0,4/0,8/1,2/2 Sekunden; die letzte Pause ist länger. Die beiden Splitterfelder verwenden die bemaßte Skizze, die genaue räumliche Darstellung wird im Spiel abgestimmt.
- Erdsäule: technische Plattform mit 2 Meter Durchmesser und vorläufig 1,25 Meter Höhe; Treffer im Ring 1–2 Meter vom Mittelpunkt, 1 Meter Rückstoß, Bosse immun. Höhe und Darstellung werden wie vereinbart im Spiel geprüft.

## Nachweise

- JavaScript: `tmp/batch-area-js-tests.log`, `tmp/batch-area-effects-tests.log`.
- Build: `tmp/batch-area-build.log`.
- Native Testgruppe: `Celest.Skills.BatchArea` im gemeinsamen Regressionslauf.
- Installation und sechs normale Dedicated-Beitritte bestätigt: `data/balancing/batch-area-runtime-status.json`, `tmp/batch-area-proof.json`. Finale persönliche Kampf-/Sichttests der einzelnen Skills wurden nicht behauptet.
