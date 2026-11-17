# Balancing: aktuelle Einstiege und Berechnungsgrundlagen

Die gespeicherten Definitionen und Berechnungen bleiben die Grundlage. Gefilterte Skilllisten und alte Bildübersichten werden nicht parallel als weiterer aktueller Katalog gepflegt.

Die umfassende Versionsprüfung vom 29. Oktober hat 558 ersetzte Sicherungen oder identische Kopien aus `data` entfernt: 382 aus der Historie und 176 alte Sicherungen im Arbeitsordner. Verwendete Testeingaben, Originalquellen und ungeklärte zusätzliche Mechaniken bleiben erhalten. Der [Prüfbericht mit erhaltenen historischen Notiz-Kontexten](../../data/reports/data-version-cleanup-20261029.json) dokumentiert Ersatzpfade, Prüfsummen und verbleibende Unsicherheiten. Diese historischen Notizen sind keine aktuellen Spielregeln oder automatisch wieder aufzunehmenden Aufgaben. Eine lokale Rückfallsicherung liegt unter `tmp/data-version-cleanup-recovery-20261029.zip`.

Gespeicherte Damage-Berichte sind Vergleichsläufe mit dem jeweils dokumentierten Datum und Eingabe-Hash, keine laufend aktualisierten Live-Schadenswerte. Bei der Bereinigung am 29. Oktober wurden ältere Vorgängerberichte einschließlich ihrer historischen Kopien entfernt; benötigte Such-Eingaben liegen separat in `data/balancing/party-buff-search-inputs.json`. Die weiterhin verwendeten Klassen-Snapshots wurden aus dem aktuellen Skillkatalog aktualisiert, ohne ihre numerischen Skillwirkungen zu ändern. Ein vollständiger neuer Balancinglauf ist damit nicht behauptet.

- **Vollständiger Skillkatalog:** [Alle Skills](all-skills.md), erzeugt aus `data/skills.json`. Enthält Wirkungen, Stufen, Klassen und vollständige Datensätze.
- **Lernlevel und Klassenansichten:** [Klassen-Skillübersichten](skill-learning-index.md). Die ausführlichen `classes/*-skills.md` bleiben für klassenabhängige Lernregeln und Detailprüfungen erhalten.
- **Skillbilder:** `SkillImages/skill-image-index.json` führt ausgewählte Bilder, Vorlagen und offene Zuordnungen; `unreal/UI/Icons/Skills/assigned-icons.json` enthält die vorbereitete Unreal-Zuordnung. `SkillImages/unreal-installation.json` weist die tatsächlich installierte Version nach. Eine vorhandene PNG allein ist noch keine Zuordnung.
- **Attribute und Umrechnungen:** [Charaktergrundlagen](../character-stat-foundation.md). Klassen-, Ausrüstungs- und Vor-Kampf-Berichte bleiben als Berechnungsszenarien erhalten; deren jeweilige Annahmen beachten.
- **Zeitlicher Kampfvergleich:** [Basis, Eigenbuffs und Gruppenbuffs gemeinsam](all-class-timed-damage.md). Die ehemaligen separaten Buff-Markdown-Dateien sind darin aufgegangen.
- **Andere Vergleichsfragen:** [Rotationssummen](all-class-damage-rotations.md), [Klassenvergleich](class-comparison.md), [Level 100 / R6](level100-r6-comparison.md), [Simulationsplan](class-simulation-plan.md). Diese rechnen unterschiedliche Szenarien und sind keine austauschbaren Duplikate.
- **Ausrüstung:** [Waffen](all-weapons-review.md), [Rüstungsteile](armor-parts.md), [R6-Sets](r6-armor-sets.md), [Upgrades](equipment-upgrades.md).
- **Fortschritt:** [Erfahrung](experience-progression.md), [Skillskalierung](../skill-progression.md).
- **Offene Entscheidungen:** [Klassen-Balancepunkte](open-class-balance-points.md), [nächste Runde](next-balance-review.md), [Reserve-Skills](reserve-skills.md). Ungeklärte Originalquellen werden nicht als erledigte oder bestätigte Definitionen behandelt.

Berechnungsskripte, Tabellenoriginale, Datenbankexporte, bestätigte Entscheidungen und eigenständige Szenarien bleiben erhalten. Die Bereinigung vom 29. Oktober 2026 ist mit Ersatzpfaden und Prüfsummen in `data/reports/documentation-cleanup-20261029.json` protokolliert; die entfernten Darstellungsdateien liegen zusätzlich in einer lokalen Sicherung unter `tmp/`.
