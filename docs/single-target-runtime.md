# Aktueller Stand der Einzelziel- und Sondermechaniken

Stand 31. Oktober 2026. Die zuletzt beauftragten Anschlüsse sind im vorhandenen
PvE-Spielpfad umgesetzt, nativ getestet und im lokalen Unreal-Spielprojekt installiert.
Prüfnachweise stehen im [Abschlussprotokoll](single-target-runtime-completed.md).

## Zuletzt abgeschlossen

- Klingentornado 65: **sechs Einzeltreffer insgesamt**, Radius 5 m, höchstens sechs
  verschiedene Gegner, maximal drei Treffer je Gegner. Unbesuchte Ziele vor
  Wiederholungen; sechs Gegner je 1, drei je 2, zwei je 3, einer maximal 3.
  Dauer = 4 / effektives Angriffstempo, begrenzt auf 1–4 s; Kosten/CD einmalig.
- Wirbelnde Klinge 126: Variante B, einmaliger Schaden an allen Gegnern in Radius
  4 m, keine Vorwärtsbewegung und keine fünf Treffer. Mana-Kurven beider Skills
  bewusst unverändert. Details: [Nahkampfflächen](physical-melee-areas.md).

- Felszähne 255: ein Initialtreffer je Gegner im Rechteck direkt vor dem Anwender,
  4 m breit und ungefähr 5 m lang, in Blickrichtung. Drei/vier sichtbare Zähne sind
  nur Darstellung, keine zusätzlichen Treffer. Keine weitere Flächenentscheidung offen.
- Tödlicher Tanz 113: gespeicherte 3–8 Einzelhitfolge, neue Zielsuche je Sprung im
  Radius 3,5 m um die aktuelle Figur, unbesuchte erreichbare Ziele vor Wiederholungen.
  Ein gerader Dash pro Zielwechsel benutzt die vorhandene Kreaturen-Durchquerung.
  Die Kapsel prüft Wände, begehbaren Boden und einen freien Landepunkt. Die Bewegung
  dauert je nach Strecke 0,10–0,17 s, der Treffer folgt am Ende des rund 0,27 s
  langen Animationsintervalls. Alle Treffer auf einen einzelnen Gegner wechseln
  bei freier Landefläche die Seite und enden gegenüber der Startposition, auch
  gegen Bosse. Kosten und Cooldown werden einmal berechnet.

- Ergänzende Nahkampfflächen: Erdbrecher 39 (Durchmesser 5 m, fünf nächste Gegner,
  etwa 1 m Rückstoß, keine Bossverschiebung), Beben 15 (Durchmesser 3 m, bestehende
  Verlangsamung), Schmetterschlag 96 (drei Stränge 4 m × 0,5 m bei 0° und ±25°,
  drei Gegner je Strang, ein voller Treffer je berührtem Strang). Gemeinsame
  Rückstoßausführung prüft Kollision/Boden und sperrt Bosse grundsätzlich.

- Erste physische Nahkampfflächen: Abräumer 3 (Trapez 2,5 m, Breite 1 → 1,5 m,
  drei nächste Ziele), Energieentladung 35 (Radius 5 m, einmalige Lebenskosten),
  Rotier Schlag 87 (Radius 2 m, alle Ziele) und Schockwelle der Regeneration 98
  (Durchmesser 5 m = Radius 2,5 m, bestehende Heilung aus tatsächlichem Schaden).
  Gemeinsame Ausführung erfasst bei Einschlag und nutzt die Einzelzielberechnungen
  je Empfänger. Details und übrige echte Geometrielücken: [Nahkampfflächen](physical-melee-areas.md).

- Gebundener Schuss 53: erster Schuss, Vorwärtsrolle zwei Meter nach rechts aus
  Sicht der Figur, zweiter Schuss auf dasselbe Ziel. Jeder Pfeil trägt die Hälfte
  des Gesamtschadens einschließlich Charakterangriff. Nur beide erfolgreichen,
  Schaden verursachenden Treffer lösen die vorhandene Fesselung (1–3 Sekunden) aus.
  Mana und 17 Sekunden Cooldown einmal beim ersten Schuss; 0,4 Sekunden Vorbereitung,
  danach Rolle im natürlichen Cliptempo (2,37 Sekunden). Keine Unverwundbarkeit.
  Separate In-place-Kopie der vorhandenen Rolle, Original unverändert.

- Dunkler Schleier 188: 0,1 Sekunden Cast, danach 0,5 Sekunden Anlauf mit kurzem
  Verschwinden/Aufblinken für andere; anschließend volle 5/8 Sekunden Tarnung.
  Selbst sichtbar, gegnerische Direktzielwahl und Näherungserkennung gesperrt,
  nur eigene Monster-Aggro gelöscht. Treffer und normale Angriffe beenden dauerhaft.
- Schattenschlag 92: Tarnungs-Einzelangriff mit einer Sekunde Sichtbarkeit nach
  Ausführung; Rückkehr nur in ununterbrochene Restzeit, ohne Laufzeitverlängerung.
- Schattendolch 90: Tarnungs-Ansturm bis drei Meter Zieloberflächenabstand;
  beim Bewegungsstart nach der Castzeit dauerhaft sichtbar, einzelner Treffer
  erst nach der Bewegung und erneuter Ziel-/Reichweitenprüfung.

- Gute Reflexe 183: 600 Sekunden Eigenbuff mit 1–10 Agilität und konstantem
  Dash-Rabatt von **0,20** normalisierter Ausdauer. Kostenminimum null.
- Dash 21: vorhandene Rangwerte für 1–2 Meter, 1–0,5 Sekunden, 6–3 Sekunden Cooldown
  und 0,50–0,20 Grund-Ausdauerkosten sind nativ angeschlossen. Mit Gute Reflexe
  kostet Rang 1 noch 0,30, Rang 10 null. Kein Mana; Sprungkosten unverändert.

- Energieausbruch 34: Schadensschild, gebundener Autoattack-Bonus, Mana-Verbrauch,
  Ende des Supports bei Manamangel, Schildbruch und Ablauf.
- Ungebrochen 177: letzte Kampfphase bei tödlichem Schaden, 80 % Lebenswiederherstellung,
  temporäre Werte, erlaubte Heilung, regulärer Tod bei weiterem tödlichem Treffer oder
  bei Ablauf; Phase und interner Cooldown über Wiederanmelden gespeichert.
- Vergessener Zauber 222: Auswahl im Skillfenster, serverseitige Prüfung und Speicherung,
  effektiver Zusatzrang einschließlich Überschreiten des Lernmaximums; gekaufte Ränge,
  Voraussetzungen und Lernkosten bleiben korrekt.
- Brecher 19/55: jeweils 500 feste Aggro bei Ausführung, auch bei Verfehlen/Block,
  unabhängig vom Schadens-Aggromultiplikator.
- Schildstoß 94: ab Rang 20 zwei Sekunden erzwungenes Gegnerziel und normale Angriffe;
  Skills und Angriffe auf andere Spieler sind während der Provokation gesperrt.
- Provozieren 158 und Aura Unterdrückung 165: definierte Schadens-Aggromultiplikatoren,
  Provozieren als Toggle mit rangabhängigem Mana-Verbrauch.

Für diese PvE-Anschlüsse ist keine weitere Regelentscheidung oder erneute Anbindung offen.
Entgiftung, Läuterung, Beharrlichkeit, Feurige Leidenschaft, die Verräter/Attentäter-Synergie
und Permafrost sind ebenfalls bereits abgeschlossen und werden nicht wieder geöffnet.

## Gemeinsame Regel für PvE und PvP

Alle Skills übernehmen zunächst dieselben Werte, Berechnungen und mechanischen
Wirkungen in PvE und PvP. Es werden keine vorsorglichen PvP-Abschwächungen oder
getrennten Skillvarianten eingeführt. Unterschiede werden erst umgesetzt, wenn
der Nutzer sie für konkrete Skills ausdrücklich vorgibt oder wir sie später
besprechen und beschließen. Aktueller Arbeitsumfang bleibt PvE; der allgemeine
PvP-Ziel-/Angriffspfad ist ein späteres Systempaket und kein offener Anschluss
jedes einzelnen bereits fertigen Skills. Das gilt auch für Schildstoß.

## Eigene spätere Pakete

Gruppen-/Begleitersichtbarkeit des Schleiers folgt erst mit diesen Systemen.
Schattenschlag ist die einzige Angriffs-Ausnahme; die frühere Ausnahme für
Schattenfalle ist auf ausdrückliche Präzisierung entfernt. Die Falle selbst
wird durch den Tarnungsanschluss nicht vorzeitig als ausführbar erklärt.

Bewegung: Kriegerischer Ansturm 233.
Für Kriegerischer Ansturm sind Schildsturm als Bewegungsreferenz, ein Meter
Rückstoß und keine Bossverschiebung bestätigt und in der Datenbank gespeichert.
Seine native Ausführung folgt im späteren Bewegungsdurchgang.
Kettenschuss 63 bleibt ausdrücklich zurückgestellt.
Gruppen, Begleiter, weitere Flächen-/Mehrfachmechaniken und Wut/Seelen bleiben eigene Pakete.


## Wegen fehlender Monsterformen zurückgestellte Darstellung

Entscheidung vom 3. November 2026: Die endgültige, am Gegnerkörper anliegende
Fessel-/Kettendarstellung wird erst ausgearbeitet, wenn die tatsächlichen
Monstermodelle, Körperformen und geeigneten Ansatzpunkte vorliegen. Eine einzelne
Kollisionskapsel ist dafür keine ausreichende Gestaltungsvorlage. Keine
vorläufigen universellen Fesselanimationen als fertige Lösung einbauen.

| Skillnummer | Skill | Zurückgestellter Teil |
| --- | --- | --- |
| 63 | Kettenschuss | Zielkörperabhängige Ketten-/Bewegungsdarstellung; bisherige Zurückstellung bleibt bestehen. |
| 229 | Spektralketten | Zwei Ketten aus dem Boden mit passender Fesselung des jeweiligen Zielkörpers; vollständige Anbindung und Sichtabnahme bleiben offen. |
| 218 | Lichtgefängnis (Licht kristallenes Gefängnis) | Endgültige Gefängnis-/Fesseldarstellung passend zur Gegnerform. |
| 125 | Windfesseln | Endgültige Fesseldarstellung passend zur Gegnerform. |
| 16 | Wasserfesseln | Endgültige Fesseldarstellung passend zur Gegnerform; Skill ist im Katalog vorhanden. |

Dies ist eine gezielte Zurückstellung der genannten offenen Arbeiten. Bereits
vorhandene Treffer-, Schadens- und Statusausführung bleibt bestehen und wird
hierdurch weder deaktiviert noch pauschal als fehlend gewertet. Weitere ähnliche
Skills erst nach konkreter Prüfung ergänzen; keine zusätzlichen Kandidaten
allein aufgrund ihres Namens als blockiert erklären.
