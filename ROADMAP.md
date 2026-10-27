# Celest Abyss – gemeinsame Projektübersicht

Aktueller abgenommener Stand am 27. Oktober 2026: Inventar/Lager Version 1 einschließlich Komfortbedienung; Hotbar Version 1 mit Itemverbrauch, tatsächlich ausführbaren Energieschlag #36/Dunkler Impuls #232 und Skill-Cooldownanzeige. Farben, erster Kampfablauf und die anschließende Korrektur für Drudis grünen Energieschlag/Cooldownanzeige sind als Arbeitsstand abgenommen. Das gesamte Skillsystem bleibt In Progress. Nächster Schritt: Feuerball #49 für Ritualist und Kugelblitz #69 für Herbalist im bestehenden Schwerpunkt. Grenzen und Testnachweise: [Frontend-Stand](docs/frontend-level.md).

Stand: 27. Oktober 2026. Der führende Aufgabenbestand für das Frontend ist [Celest Abyss-UE auf GitHub Projects](https://github.com/users/MartinKruess/projects/7). Dort stehen die aktuellen Checklisten und Status. Diese Datei dient als Einstieg zu den Fachnotizen; ihre Themenliste ist keine zweite Statusliste. Der vereinbarte Inventar-/Lagertest ist als Version 1 abgeschlossen; nächster geplanter Schwerpunkt ist das bestehende Skillpaket.

Entwicklungsstart laut Nutzerwunsch: Mit der bereits eingerichteten lokalen Testanmeldung automatisch bis zur Charakterauswahl starten; der Nutzer wählt seinen Charakter selbst. `unreal/StartDevelopment.ps1` verwendet dafür standardmäßig `Selection`. Zugangsdaten ausschließlich aus der vorhandenen lokalen Testdatei über den normalen Login-Ablauf verwenden, nicht ausgeben oder ins Repository kopieren. Nicht automatisch einen Charakter betreten und keine aktive Spiel-Sitzung für eine Anmeldung unterbrechen.

Die Statusfolge im Board lautet Todo → PERMA → In Progress → Version → Testing → Error → Done. PERMA umfasst dauerhaft gepflegte Bereiche; es bedeutet weder bereits begonnen noch fertig. „Version“ bezeichnet einen nutzbaren Teilumfang mit ausdrücklich offenen späteren Erweiterungen, nicht den Abschluss des gesamten Bereichs. „Error“ ist für bestätigte Fehler vorgesehen. Das Frontend bleibt derzeit lokal und wird durch die Boardpflege nicht gepusht.

## Nächste Planungsschritte

Abgeschlossen: **Inventar und persönliches Lager, Version 1 einschließlich Komfortbedienung**. Aufheben, Teilen, Stapeln, Verbrauch, Gold-/Itemtransfers, charaktergebundene Speicherung und Wiederanmeldung sind abgenommen. Auch Lager-Doppelklick in beide Richtungen, Mengenwahl und Aufräumen sind vom Nutzer bestätigt. Technische Grenzfall- und Revisionsprüfungen bestehen. Wegwerfen mit Itemregeln, Belegung bei Bestand 0 und weitere Optik folgen später. Details: [Inventar-/Lagertest](docs/inventory-test-slice.md).

Aktueller Schwerpunkt: **Skillsystem**, Mechanik für Mechanik mit Sichtprüfung im Spiel. Nutzbarer erster Projektilpfad: Energieschlag #36 für Luminet/Heiler/Druide und Dunkler Impuls #232 für Ritualist. Numerische Rang-/Klassenwerte aus dem Katalog, Cast, Mana und Cooldown am erfolgreichen Castende, kostenloser Abbruch bei Bewegung oder ungültigem Ziel/Mana, Schaden beim echten Treffer. Native Prüfung und Nutzerabnahme des ersten Spielpfads bestehen. Noch kein vollständiges aktives Skillpaket, keine allgemeine Buff-/Begleiter-/PvP-Umsetzung.

Auto-Attacks: 6 cm Kern, 11 m/s, 1,1 Angriffe/s; Rechtsklick schaltet dauerhaftes Angreifen ein/aus. Energieschlag/Dunkler Impuls: 12 cm Kern und 8 m/s. Vorläufig 10 m Zielreichweite, höchstens 15 m tatsächlicher Verfolgungsweg. Kräuterkundler/Druide grün, Ritualist dunkel/silbrig, Luminet weiß-violett, Heiler bläulich. Farben sind als Arbeitsstand akzeptiert, obwohl kleine schnelle Strukturen schwer erkennbar bleiben. Die fehlerhafte Druide-Zuordnung wurde einschließlich Klassenalias korrigiert. Materialien und Nutzerreferenz unter `unreal/VFX/References/`; genauere Fachnotizen im Frontend-Stand.

Hotbar Version 1: Zahlenreihe und F-Reihe/Klicks aktivieren zugewiesene unterstützte Skills beziehungsweise Items. Skillgebundene Cooldowns zeigen Restsekunden, Abdunklung und Balken und bleiben beim Verschieben erhalten; Mana-Mangel dimmt ebenfalls. Neue Belegungen standardmäßig unverschlossen. Noch offen: weitere Skills/Sonderzustände, Item-Cooldownanzeige, Belegung bei Itembestand 0, Cooldowns über Wiederanmeldung. Skillmechanik bleibt Zuständigkeit des Skillsystems.

Als Nächstes Feuerball und Kugelblitz aufbauen und abnehmen, danach komplexere Effekte. Niagara/Materialien zuerst verwenden; eigens modellierte Meshes bei Bedarf ergänzen. Keine unabhängige Welt-/Monster-/Itembaustelle anfangen. Ruhigere, eigens abgestimmte Kurzanimationen sind weiterhin offen; vorhandene akzeptierte Animationsassets erhalten. Testszene: Trainingsziel 2 mit bestätigtem Zwei-Meter-Rückzug, besiegbare Testkreatur 3 und Lager.

Präzisierung des Nutzers: Entscheidend ist die Trennung der tatsächlichen Trefferwege für aktive Skills **und Auto-Attacks**. Nahkampfangriffe sollen über den passenden Waffen-/Nahkampftreffer ausgeführt werden und kein generisches Projektil benötigen. Bogen-/Wurf-/andere Projektilangriffe erzeugen ein tatsächliches Projektil. Trefferweg und erlaubte Reichweite werden getrennt von physischer/magischer Schadensart definiert; keine pauschale Zuordnung allein nach Charakterklasse. Vorhandene Ausführungspfade zuerst darauf prüfen. Diese Anforderung ist noch keine implementierte Umstellung und ändert keine bestehenden Schadens-/Reichweitenwerte oder Animationsassets.

Gezielte kleine Fernkampfgeschosse sollen dem adressierten Gegner folgen, sowohl als Kreatur als auch später als Spielerziel. Die insgesamt zurückgelegte Flugstrecke wird auf 150 Prozent der regulären Angriffs-/Skillreichweite begrenzt (20 m normal → höchstens 30 m Flugweg); keine endlose Verfolgung nach Flucht/Teleport. Die genannten ein bis zweieinhalb Sekunden sind Beispiele, kein bestätigtes universelles Projektiltempo. Flächenangriffe verfolgen dagegen keinen Gegner: Der beim Auslösen festgelegte Bereich bleibt ortsfest, sodass ein Ziel zwischen mehreren Treffern hinauslaufen kann. Der konkrete neue Versuch nutzt Trainingsziel 2, vorab um zwei 1-m-Felder in Welt-X versetzt und beim echten Kugelabschuss zwei Meter vom Schützen weg gleitend. Bestehende Animationen und Abwurfzeitpunkte erhalten.

Bestätigte zeitliche Reihenfolge aktiver Skills: Bereit/drückbar bei abgelaufenem Cooldown, genügend Mana und erfüllten zusätzlichen Ausführungsvoraussetzungen (etwa vorheriger Skill der Dreierkombination). Tastendruck auf die zugewiesene Belegung startet nach serverseitiger Prüfung den Cast. Erst nach der jeweiligen Castzeit: Mana abbuchen, Angriff auslösen und Cooldown beginnen. Keine feste Verzögerung von einer Sekunde; Castzeit 0 löst unmittelbar aus. Bei Projektilen ist die Auslösung der Abschuss, die Trefferwirkung folgt erst bei tatsächlichem Einschlag.

Bestätigte Abbruchregeln: Normales Laufen unterbricht den Cast. Ist ein benötigtes Ziel am Castende tot, verschwunden oder außerhalb der erlaubten Reichweite, wird der Cast ebenfalls abgebrochen. Ein Abbruch vor erfolgreicher Auslösung verursacht weder Manakosten noch Cooldown; bei weiter erfüllten Voraussetzungen kann erneut gecastet werden. Am Castende Mana serverseitig erneut prüfen; bei Mangel keine Auslösung, keine Abbuchung und kein Cooldown, dazu eine Rückmeldung. Bei Erfolg gehören erneute Prüfung, Abbuchung, Auslösung und Cooldownbeginn zum selben autoritativen Ablauf. Die Zielregel gilt vor der Auslösung und trifft keine neue Aussage über bereits fliegende Projektile. Bewegungsfähige Casts oder weitere spezielle Unterbrechungen nur anhand ausdrücklich bestätigter Skillregeln ergänzen. Damit sind die abgefragten Grundregeln entschieden; die allgemeine Implementierung steht noch aus.

Im Board ergänzen **Priorität** und **Etappe** den Bearbeitungsstatus. Genau ein Hauptbereich ist Fokus; Abhängigkeiten werden nur so weit ausgebaut, wie er sie benötigt. Immer eine Unteraufgabe bearbeiten, prüfen und abschließen, bevor die nächste beginnt. Neue Ideen sammeln; den Schwerpunkt nur wegen nötiger Abhängigkeiten, blockierender Fehler oder einer gemeinsam geänderten Priorität verlassen.

Kapazitätsgrenzen: **In Progress 6, Testing 4, Error 4**. Vor Beginn weiterer Arbeit die Warteschlangen prüfen. Bei vollem Testing zuerst testen/abnehmen, bei vollem Error zuerst Fehler beheben; ein volles In Progress verhindert weitere Anfänge. Die Grenzen sind kein Zielwert. Begonnene Arbeit nicht allein zum Einhalten des Limits zurück nach Todo oder PERMA schieben; die Anzahl durch tatsächliches Abschließen und Abnehmen reduzieren. Netzwerk-Synchronisation und Balancing wurden anschließend auf ausdrücklichen Nutzerwunsch als dauerhafte Pflegebereiche nach PERMA eingeordnet. Inventar wechselt nach tatsächlicher Umsetzung und Abnahme des vereinbarten Umfangs nach Version; es wird nicht nur zum Freiräumen verschoben. Erst bei weniger als sechs laufenden Karten kann ein weiterer Bereich beginnen. Version ist für einen tatsächlich bereiten Teilumfang erlaubt, auch wenn spätere Kampfintegration erneute Anpassungen erfordert; diese Folgeschritte ausdrücklich notieren. Weder ungetesteten Pflichtumfang noch bekannte Fehler zum Freiräumen verstecken.

PERMA-Bereiche: Netzwerk-Synchronisation, Balancing und Spielwerte, Weltgestaltung, Dungeons/Instanzen, Loot/Belohnungen und NPCs/Interaktion. Stand und Priorität bleiben separat dokumentiert; Weltgestaltung ist weiterhin später. Konkrete Pflegearbeiten erhalten einen begrenzten Umfang und Prüfabschluss. Chat, Freunde, Blockliste, Gruppen und Gildensystem sind in einer gemeinsamen Todo-Karte geplant; vorhandene Backend-Chatgrundlagen bleiben darin als erledigt dokumentiert.

Reihenfolge: (1) Inventar und Lager; (2) Skillpaket und nötige Kampf-/Animations-/Werteanbindung sowie Hotbar-Abnahme mit einem ausführbaren Testskill und Testtrank; Ausrüstung separat weiterführen; (3) Gegner-/Kampfkreislauf mit Spawns, Beute und XP; (4) NPCs, Quests und daraus abgeleitete Gebietsplanung; (5) weitere soziale, wirtschaftliche und Dungeon-Systeme; (6) aufwendige Weltgestaltung und Auslieferung. Zunächst PvE; PvP kommt später. Die ausführlichen Abschlusskriterien und Abhängigkeiten stehen im Board.

Bestehende Grundlagen mit „Vorerst ausreichend“ werden aktuell nicht erweitert. Die Etappen sind eine Arbeitsreihenfolge, keine Termine. Zunächst Systeme in einer schlanken Testwelt entwickeln; aufwendige Modelle, Umgebung und Atmosphäre erst danach.

Die fachliche Itemüberarbeitung ist noch offen: Waffen/Rüstung wurden teilweise bearbeitet, übrige Items und viele Regeln noch nicht abschließend geprüft. Eigene Todo-Karte „Itemkatalog und Itemregeln überarbeiten“ nach dem begrenzten Inventar-/Lagertest und vor vollständiger Kataloganbindung. Vorhandene Datenbankwerte nicht pauschal als abgestimmt behandeln; die Testtränke sind keine Freigabe des gesamten Katalogs. Für diese spätere Arbeit vorgemerkt: Hotbar-Trankbelegung bei Bestand 0 ausgegraut erhalten und bei neuem Bestand desselben Tranks automatisch wieder aktivieren. Jetzt keine Umsetzung dieser Erweiterung.

## Aktuell nachzuverfolgen

| Thema | Nächster offener Abgleich | Grundlage |
| --- | --- | --- |
| Spielbeitritt, Speicherung und Wiederherstellung | Aktuelle Lebenszyklus-Korrekturen im vollständigen Spielablauf mit mehreren Clients abnehmen; fehlgeschlagene Saves und Wiederanlauf prüfen. | [Frontend-Stand](docs/frontend-level.md), [Backend-Anbindung](docs/unreal-backend-connection.md) |
| Fähigkeiten und Charakterwerte | Verbleibende fachliche Entscheidungen und den aktuellen Stand von Lernen, Voraussetzungen, Effekten und Kampfverwendung getrennt erfassen. Vorhandene UI-Reviews berücksichtigen. | [Frontend-Stand](docs/frontend-level.md), [Skill-Fortschritt](docs/skill-progression.md), [Skilleffekte](docs/skill-effects.md), [Charakterwerte](docs/character-stat-foundation.md) |
| Balancing | Offene Klassenpunkte prüfen; Modellrechnungen später im tatsächlichen Kampf überprüfen. | [Nächste Balance-Runde](docs/balancing/next-balance-review.md), [Offene Klassenpunkte](docs/balancing/open-class-balance-points.md) |
| Animationen und Zaubereffekte | Aktuellen Entwurfs- und Freigabestand gemeinsam festhalten und nächste Sichtprüfung auswählen. | [Frontend-Stand](docs/frontend-level.md), [Animations-Skill](.agents/skills/character-animation/SKILL.md) |

## Weitere Arbeitspakete

Diese Liste bündelt Themen aus bestehenden Plänen. Sie bedeutet nicht, dass jeder Teil noch unimplementiert ist; insbesondere der ältere Backend-Plan muss mit den neueren Unreal-Notizen abgeglichen werden.

- **Kampf und Spielwelt:** Skill-Ausführung, Gegner, Spawnverhalten, Loot und Fortschritt zu einem spielbaren Ablauf verbinden; vorhandenen Stand zuerst prüfen.
- **Inventar und Ausrüstung:** Item-Instanzen, Stacks, Ausrüsten, Verbrauch und Lager; Zuständigkeiten zwischen Dedicated Server und Backend klären.
- **Wirtschaft:** Händler, Crafting, Upgrades und später Auktionshaus samt sicherer Zustellung.
- **Quests und NPCs:** Voraussetzungen, Ziele, Fortschritt, Belohnungen und stabile Zuordnungen.
- **Kommunikation:** Privat-, Gruppen-, Gilden-/Allianz- und Lokalchat sowie Freunde und Online-Status.
- **Moderation und Support:** Offene Regeln, Fallbearbeitung, Oberfläche und Sanktionen vervollständigen.
- **Accounts und Betrieb:** Passwortreset, E-Mail-Verifizierung, gegebenenfalls Steam-Anmeldung; Backups, Wiederherstellung, CI und Lasttests.
- **Auslieferung:** Eigenständiges paketiertes Dedicated-Server-Build und Client-Auslieferung vorbereiten.
- **Später:** Mehrweltbetrieb und Skill Creator; keine unmittelbare Priorität aus dieser Übersicht ableiten.

Details: [Backend-Plan](docs/backend-plan.md), [Unreal-Übernahmeplan](docs/unreal-legacy-migration-plan.md), [Balancing-Index](docs/balancing/index.md).

## Neue Ideen und nicht zu vergessende Punkte

Hier neue Punkte zuerst kurz eintragen, bevor sie in einem Chat verloren gehen. Noch keine zusätzlichen Ideen eingetragen.

## So halten wir die Übersicht aktuell

- Nach einem abgeschlossenen Arbeitspaket den Stand und den nächsten offenen Schritt aktualisieren.
- „Implementiert“, „getestet“ und „gemeinsam abgenommen“ ausdrücklich unterscheiden.
- Bei widersprüchlichen Notizen die jüngste bestätigte Entscheidung prüfen; alte Checkboxen sind kein sicherer aktueller Status.
- Technische Details bleiben in den verlinkten Fachdateien. Hier stehen Priorität, nächster Schritt und offene Entscheidungen.
- Checklisten und Status im GitHub-Board pflegen; diese Übersicht und die Fachdateien liefern Kontext und technische Details.
