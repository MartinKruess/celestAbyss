# Feature-Branches und Integration

`dev` enthält den gemeinsamen Entwicklungsstand. Neue Funktionen beginnen mit
`codex/feature-<thema>` auf Basis des aktuellen `dev`. Fertige Änderungen werden
nach den passenden Prüfungen nach `dev` integriert. Noch offene Änderungen
anderer Funktionen bleiben auf eigenen Branches. `main` wird separat behandelt.

## Zusammenführung am 17. November 2026

Integriert werden `origin/dev` mit Stand `9caf21d` und der geprüfte Spielstand
`codex/pet-balancing` mit Stand `1bb6366`. Der bisherige Backend-Review auf `dev`
war ein zusammengefasster Checkpoint. Alle abweichenden ausführbaren Dateien
dieses Checkpoints sind bereits mit identischem Inhalt in der Historie des
Spielbranches enthalten. Der Spielbranch enthält ihre späteren Überarbeitungen.
Die 183 übrigen, nicht identisch in dieser Historie gefundenen Dateien sind
archivierte Balance-Snapshots. Die spätere Bereinigung dieser Archive bleibt
erhalten. Die Zusammenführung übernimmt deshalb den aktuellen Spielbaum und
verknüpft beide Historien mit einem Merge-Commit. Hinzu kommen diese
Workflow-Dokumentation und die entsprechende Regel in `AGENTS.md`.

Der komplette Backend-Testlauf vor dem Merge ergibt 758 bestandene Tests von
760. Offen bleiben zwei bereits im Ausgangsstand vorhandene Befunde:

- `tests/skillTree.test.js`: Butcher-Skillbaum, Skill 14.
- `tests/timedDamageSimulation.test.js`: gespeicherter Schadensvergleich,
  Butcher / Schmetterschlag, Cooldown-Abstände.

Die letzte Prüfung des unveränderten Unreal-Spielcodes bestand aus Build,
Inventory-/Taming-Test, 41 nativen Kampf-Regressionsgruppen sowie 14 nativen
Frontend-Tests und 29 isolierten HTTP-Anfragen. Der normale Charakterbeitritt
mit Dieter und die nebeneinanderliegenden Begleiteranzeigen wurden im Spiel
geprüft. Für diesen Git-Merge wird kein neues Spielupdate installiert.

## GitHub-Abgleich am 27. November 2026

Der lokale Entwicklungsstand enthält die integrierten Heiler-Effekte. Der
[aktuelle Heiler-Status](balancing/classes/healer-skills.md#stand-der-visuellen-skill-effekte-am-27-november-2026)
hält die verbleibenden Effekte und Animationsarbeiten fest.

Der Backend-Testlauf am lokalen Integrationsstand vor dem Dokumentations-Commit
ergab 774 bestandene Tests von 776. Die zwei bereits bekannten Fehler bleiben
offen:

- `tests/skillTree.test.js`: Butcher-Skillbaum, Skill 14.
- `tests/timedDamageSimulation.test.js`: gespeicherter Schadensvergleich,
  Butcher / Schmetterschlag, Cooldown-Abstände.
