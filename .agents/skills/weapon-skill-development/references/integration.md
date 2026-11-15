# Einstiegspunkte und Übernahme

Stand: 06.11.2026. Pfade relativ zum Repository; vor Anwendung aktuelle Implementierung und Skriptparameter lesen.

## Definitionen und gemeinsame Ausführung

- Klassenidentität: `services/classIdentity.js`, `data/class-lineages.json`, `scripts/exportClassLineages.js`.
- Charaktere/Katalog: `services/characters.js`, `services/characterSkills.js`, `services/skillTree.js`, `services/characterStats.js`; Erstellungsexport `scripts/exportCharacterCreationCatalog.js`.
- Admission/Persistenz: `services/play.js`, `services/skillCooldowns.js`, `routes/playRoutes.js`, `models/playAdmissionSchema.js`. Bestehende Wiederholungs-, Recovery- und Speicherverträge erhalten.
- Native Basis: `unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/`.
- Gemeinsame Mechanik dort: `Public/CelestSkillDamage.h`, `Public/CelestCombatSource.h`, `Public/CelestSpatialTargets.h`, `Public/CelestAreaPlan.h`, `Public/CelestCombatActionState.h` samt Implementierungen; tatsächliche Semantik vor Wiederverwendung lesen.
- Rang-/Replikationsvertrag: `Public/CelestSkills.h`, `Public/CelestPlayTypes.h`, `Public/CelestPlayerState.h`, `Private/Tests/CelestDebuffTests.cpp`.
- Beispiele: `Private/CelestMeleeAutoAttack.cpp`, `Private/CelestShieldSkills.cpp`, `Private/CelestArrowAttacks.cpp`, `Private/CelestBoundShot.cpp`. Skillnummer und aktuelle Zuordnung vor Übernahme prüfen.
- Entscheidungen gezielt in `docs/frontend-level.md` und Fachberichten suchen; historische Zwischenstände sind keine aktuelle Freigabe. Für Migrationen `docs/data-migrations.txt` lesen. Ein Animationsentwurf verlangt keine Datenbankmigration.

## Native Pluginfreigabe

Vertrag: `docs/frontend-release.txt`.

1. `unreal/BuildFrontendApi.ps1` baut und schreibt das Hashmanifest.
2. `unreal/TestCombatReuse.ps1` und `unreal/TestFrontendApi.ps1` erzeugen Kampf- und HTTP-Nachweise für denselben Stand. Bestehende Nachweise verwenden, wenn `Assert-FrontendRelease` aus `unreal/FrontendRelease.ps1` die Übereinstimmung bestätigt und keine neuen Änderungen/offenen Fehler Wiederholung verlangen.
3. `unreal/InstallFrontendPlugin.ps1` prüft Nachweise, Zielprojekt und Prozesse, sichert ersetzte Dateien und verifiziert Hashes. Freigabeprüfung nicht durch manuelles Kopieren umgehen.

Asset-/Animationsinstaller haben zusätzliche fachliche Schritte. Nicht sämtliche historischen Imports ausführen. Repoquellen, installierte Dateien und geladener Prozessstand sind getrennte Nachweise.

## Normaler Teststart

`unreal/StartDevelopment.ps1 -Mode Selection` öffnet über normalen Login die Auswahl; `-Mode Play -CharacterName ...` nutzt reguläre Auswahl und Admission. Lokales Testkonto prüfen, Zugangsdaten nicht ausgeben. `unreal/StartDedicated.mjs` startet Dedicated mit Backendanbindung/Supervisor; laufenden Zustand vor Doppelstart prüfen. Backend muss bereit sein.

Charakterauswahl ist ein Übergabepunkt, kein Nachweis für einen geladenen Spielcharakter. Dafür zählen Pawn, Werte, Skillkatalog und HUD. Persönliche Abnahme nur für den tatsächlich getesteten Umfang melden.
