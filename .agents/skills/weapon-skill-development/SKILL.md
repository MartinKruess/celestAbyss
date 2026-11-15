---
name: weapon-skill-development
description: Entwickle und integriere Waffen, Spielskills und Klassenanbindungen in CelestAbyss mit bestehender Dedicated-Architektur, Assetzuordnung und Spielprüfung. Bei neuen Waffenfamilien, Kampffähigkeiten oder deren Laufzeitanbindung anwenden.
---

# Waffen und Spielskills für CelestAbyss

## Auftrag und vorhandener Stand

Zuerst `AGENTS.md`, die betroffenen Definitionen, Laufzeitverbraucher und bisherigen Entscheidungen lesen. Arbeitswurzel aus dem aktuellen Checkout bestimmen; lokale Engine- und Spielpfade prüfen. Das Repo-Hostprojekt ist nicht automatisch das eigentliche Spielprojekt. Bei Animationen zusätzlich den benachbarten [Animations-Skill](../character-animation/SKILL.md) anwenden.

- Klasse, Waffe, Skillnummer und Umfang bestimmen: Vorschau, Mechanik, Animation, Effekt oder vollständige Einbindung. Ein Waffenentwurf beauftragt keine neuen Balancewerte oder Klassenumbauten. Bereits beschlossene Eigenschaften nicht erneut erfinden.
- Vorhandene Assets, Zuordnung und tatsächliche Spielanbindung getrennt prüfen. Ältere eindeutig zugeordnete Fassungen zählen als vorhanden; Überarbeitung getrennt führen. Aktuelle Zuordnung schlägt Dateiname oder vermeintlich neueste Entwurfsnummer.
- Skillbilder nach dem Bestandsverfahren in `AGENTS.md` prüfen. Vor Bestandsauskünften Registry-Refresh ausführen und die verbindliche Liste lesen. Quellen außerhalb von Assigned nicht als installierte Bilder zählen.
- Bei neuen Klassen/Charakteranbindungen bestehende Klassenidentität, Entwicklungslinie, Erstellungskatalog, Startausstattung und gelernte Skills prüfen. Gespeicherte Charakterdaten und Testcharaktere nicht allein für einen Entwurf umschreiben oder neu anlegen.

## Definition und gemeinsame Ausführung

Den Vertrag aus Katalog und Entscheidungen zusammenstellen: Zielart, Reichweite/Geometrie, Kontaktfolge, Kosten, Cooldown, Wirkung, Abbruch und Darstellung. Ungeklärte Werte offen kennzeichnen. Sichtbarer Effektradius und Cliplänge definieren keine Gameplayreichweite oder Castzeit.

Vor neuem Spezialcode gemeinsame Pfade für Treffer, Zielannäherung, Kosten, Cooldowns, Status und Speicherung suchen. Bestehende Verträge erweitern, wenn die Mechanik hineinpasst; keine parallelen Kopien mit abweichenden Regeln schaffen. Bei Laufzeitarbeit [references/integration.md](references/integration.md) für Einstiegspunkte und Freigabewerkzeuge lesen.

## Verbindliche Zuständigkeiten

- Client: Eingaben und Darstellung des bestätigten Zustands. Vorhandene Vorhersage ersetzt keine Serverautorität.
- Unreal Dedicated Server: verbindliche Entscheidung über Ziele, Treffer, Schaden, Heilung, Status, Ressourcen und Cooldowns. Definitionen und Persistenz über die Backend-API beziehen; keine direkte Datenbankanbindung vom Client oder Dedicated hinzufügen.
- Backend und Datenbank: Definitionen und Persistenz. Backend-Simulationen ersetzen keine Kampfausführung im Dedicated.
- Neue Ausführungsfelder standardmäßig Dedicated-only behandeln. Für replizierte Felder konkreten Clientverbraucher und kleinste benötigte Darstellung benennen. Vollständigen Replikationsvertrag nach `AGENTS.md` prüfen; keine pauschale Vergrößerung des Paketlimits.

## Mechanik, Waffen und Darstellung

Kosten-/Cooldownbeginn und Kontaktfolge aus dem vereinbarten Vertrag ableiten. Bei mehreren Kontakten unterscheiden, was einmal pro Aktion und was pro Treffer gilt. Ein VFX-Kontakt erzeugt keine zusätzliche Zahlung oder Schadensausführung. Bei Zielverlust, Tod, Kontrolle oder Bewegungsabbruch ausstehende Kontakte/Timer entsprechend dem Vertrag beenden; bewusst unabhängige bereits abgeschossene Projektile nicht pauschal abbrechen.

Animationstempo, Castzeit, Projektilfreigabe, Kontakt und Rückkehr getrennt behandeln. Kontaktframes mit Quell-fps und tatsächlicher Abspielrate umrechnen. Kosmetische Waffen und Effekte an bestätigte Phasen anbinden; sie verleihen keine Ausrüstungswerte und belegen keine fertige Inventaranbindung.

Bei Waffenfamilien benötigte Zustände und Ereignisse festhalten: Idle, Prepare, Ready, Fight, Verstauen, Bewegung, Sprung, Fall und Landung soweit relevant. Namen schreiben keine universellen Übergänge vor. Akzeptierte Standposen, Docks und vorhandene Bewegungen erhalten; Verhalten beim Loslaufen ausdrücklich prüfen. Vorschauen dürfen Dummys verwenden; Spielbeitritt über den normalen Ablauf prüfen.

## Prüfung und Übernahme

Zur Änderung passende Backend- und native Regressionen durchführen. Bei geändertem Replikationsvertrag vollständige 13-Klassen-Katalog- und Reflection-Prüfungen aus `AGENTS.md` einbeziehen. Gemeinsame Ausführungspfade zusätzlich an einem bestehenden Verbraucher prüfen.

Native Pluginänderungen über den aktuellen Build-/Test-/Installationsablauf der Referenz übernehmen. Keine DLL in laufendem Editor oder Dedicated austauschen. Vor nötigem Neustart normale Abmeldung/Speicherung und aktive Sitzungen prüfen. Reine Assetänderungen verlangen keinen nativen Neubau; Assetinstaller haben eigene Sicherungs- und Synchronisationsschritte.

Nach Eintritts-/Replikationsänderungen normal zum Dedicated beitreten: geladener Charakter, Werte, Skillkatalog und HUD. Bei Waffen-/Skillanbindung Aktion, Abbruch, Rückkehr und relevante Bewegungsübergänge im Spiel prüfen. Ein Charaktertest ersetzt keine Katalogprüfung aller Klassen; Build oder Charakterauswahl ersetzen keinen Spielbeitritt. Nicht durchgeführte Live-/Mehrclientprüfungen ausdrücklich offen lassen.

Abschluss nachprüfbar berichten: Änderung, Tests, installierter Stand, persönliche Sichtabnahme und offene Punkte. Entscheidungen dauerhaft bei der betroffenen Zuordnung dokumentieren; `tmp/` ist kein dauerhafter Wissensspeicher. Das Aktualisieren dieses Skills beauftragt keine Asset- oder Gameplayänderung.
