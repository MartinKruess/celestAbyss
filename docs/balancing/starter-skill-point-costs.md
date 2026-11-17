# Skillpunktkosten

Die vollständigen Stufenpreise sind in Skillkatalog und Entwicklungsdatenbank gespeichert. Die Tabelle „Skillpunktkosten je Stufe“ in jeder Klassendatei zeigt sämtliche Einzelkosten und die tatsächliche Klassensumme.

Regulärer Ausbau: 300 SP je Skill. Erstes Lernlevel ab 55: 400 SP je Skill. Kosten steigen innerhalb des Skills. Bereits festgelegte günstige Einstiegsstufen bleiben erhalten, soweit der Skill mehrere Stufen hat. Taming-Skills kosten ihre bisherigen Freischaltkosten plus einen SP mehr pro weiterer Stufe. Ein einstufiger regulärer Skill kostet 300 beziehungsweise 400 SP. Das alte Feld `skillpoints` ist historisch; `skillPointCosts` ist maßgeblich.

Die Levelvergabe bis einschließlich Level 40 umfasst genau 2000 SP. Die am 27. Oktober 2026 erneut bestätigte Tabelle je erreichtem Level steht in [skill-point-level-awards.json](../../data/balancing/skill-point-level-awards.json): Level 1 startet mit 0, Level 40 vergibt 300 SP. Der Dedicated zählt bei mehreren Levelaufstiegen alle erreichten Belohnungen und speichert SP zusammen mit XP/Level. Ab Level 41 gibt es keine festen Level-SP; zufällige Monster-SP bleiben gesondert zu definieren. Vorhandene Charakterstände werden nicht rückwirkend aufgestockt. Weitere Lernlevel je Ausbaustufe und Oberwelt-SP-Belohnungen sind getrennte Aufgaben.
