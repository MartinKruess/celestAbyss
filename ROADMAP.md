# Celest Abyss – gemeinsame Projektübersicht

## Tagesabschluss – 18. November 2026

**Pet-/Slime-Grundstand erweitert, installiert und gemeinsam im Spiel geprüft.**
Die heutigen Arbeiten umfassen Blue-Slime-Taming und Petanbindung, stündlichen
Hunger ab Pet-Level 10 bei beschworener Onlinezeit, Futteraktionen und
Vertrauensquellen sowie die futterabhängigen Slime-Entwicklungen. Ab der fünften
gleichen Gabe steht die Richtung fest; nach 25 passenden Fütterungen folgt die
Endform. Gift-, Metall- und Wasser-/Beeren-Optik sind einschließlich Gesichtern
ab Level 10, Wachstum auf Level 10/40, Farbentwicklung und räumlichen
Einschlüssen im Spiel. Normale wilde Slimes bleiben gesichtslos.

Sammelressourcen für Eisenerz, Giftpilze, Heilkräuter und Beeren sowie kaufbares
Wolfsfutter sind für Tests vorhanden. Ressourcen respawnen im Test nach
30 Sekunden. Die Itembedienung besitzt Linksklick-Auswahl und feste Itemkarten.
Pets haben getrenntes Kampf- und Folgetempo mit sanftem Aufholen; die sichtbare
Bewegung von Körpern und Namensschildern wird zwischen Serverupdates geglättet.
Die verbesserte Farbe und der geglättete schnelle Slime wurden vom Nutzer
positiv beurteilt. [Slime-Stand](docs/slime-pet-runtime.md),
[Folgetempo und Glättung](docs/pet-follow-speed.md).

**Offen nach der gemeinsamen Spielprüfung:**

- Ressourcen sammeln und automatisch anlaufen funktioniert weiterhin nicht
  durchgehend zuverlässig; Erreichbarkeit, Positionierung und Interaktion
  gezielt nacharbeiten. Der bisherige Ansatz gilt nicht als fertig abgenommen.
- Ressourcen-Platzhalter durch passende Assets ersetzen; Ressourcen-/Itembilder
  und Slime-Porträts ergänzen.
- Charakter- und Waffenbewegungen weiter abstimmen, insbesondere das Gleiten
  mit gezogenem Schwert und Übergänge beim Bewegen.
- Weitere Pet-/Slime-Animationen und artspezifische aktive/passive Fähigkeiten
  ausarbeiten. Die optischen Gift-/Wasserformen ersetzen noch kein vollständiges
  zugehöriges Angriffsskillset. Spätere Reise-/Reittierdarstellung bleibt offen.

Finaler Prüfstand: Build, Pet-/Inventarregression, 41 native Kampfgruppen und
14 Frontendtests mit 29 isolierten HTTP-Anfragen bestanden. Normale
Dedicated-Beitritte mit Pawn, Werten, vollständigem Skillkatalog und HUD sowie
reale Client-Zwischenbewegungen sind geprüft. Bekannter letzter
Backend-Gesamtstand: 763/765; die bestehenden Fehler bei Butcher-Skill 14 und
Schmetterschlag bleiben dokumentiert. Kein neuer Backend-Gesamtlauf für die
abschließenden Darstellungsänderungen.

Alle heutigen Funktionsänderungen sind lokal nach `dev` integriert, zuletzt
`b10e522` für die Glättung. Dieser Dokumentationsabschluss sichert auch die
bislang offenen Pet-Projektnotizen. Die separaten Dash-/Animationsarbeiten auf
`codex/feature-combat-polish` bleiben außerhalb dieses Abschlusses. Kein Push
beauftragt. Die folgenden Abschnitte sind historische Zwischenstände.

## Historischer Abgleich – 17. November 2026

**Begleiter: Version 1 spielbar und gemeinsam geprüft.** Der erste Umfang umfasst
Grauwolf-Taming mit Bindungsstein und Abbruchregeln, individuelle Karten mit drei
Formationsplätzen, Inventar/Lager, Beschwören/Zurückrufen, Relog-Persistenz,
Folgen und Auto-Attack, Hindernis-/Rampensuche, Aggro, Schaden und Tod. EP,
Levelentwicklung, Skillpunkte und Vertrauen sind angebunden. Lebenstransfer,
Verstärkung des Körpers und Macht des Begleiters wirken auf tatsächliche Pets.
Einmalige Namenseingabe nach erfolgreicher Zähmung und individuelle Anzeige
sind im Spiel geprüft. Formationskarten und Lebens-/Buffanzeigen haben
getrennte Auswahlaufgaben; beschworene Pets stehen oben links nebeneinander.

Die GitHub-Karte **Begleiter** erhält Status **Version** für diesen nutzbaren
Grundumfang. Kreaturspezifische aktive/passive Fähigkeiten, Modelle,
Animationen einschließlich Taming-Geste/VFX, weitere Arten, Entwicklungsstufen,
zusätzliche Vertrauensaktivitäten und späteres Umbenennen sind Folgearbeiten.
Gruppen-/Auktionshaus-/Supporter-Anbindung und umfassende Mehrclientabnahme
folgen mit ihren jeweiligen Systemen. Ressourcenauffüllung beim Levelaufstieg
bleibt für Spieler und Pets offen. [Begleiterdetails](docs/balancing/pet-wolves.md).

**Nächster Fokus:** Charakter-Skills und deren Animationen/Effekte weiterführen.
Bekannte Dash-/Bedienungsfehler sowie Waffen-Ziehen/Wegstecken und Bewegungs-
übergänge bleiben gezielte offene Arbeiten. Die vorhandenen Animations- und
Skillsystemkarten bleiben In Progress; weitere Pet-Inhalte sind vorerst später.

Prüfstand des installierten Begleitercodes: Build, Inventory-/Taming-Prüfung,
41 native Kampfgruppen, 14 native Frontendtests und 29 isolierte HTTP-Anfragen
bestanden; normale Charakterbeitritte und gemeinsame Spieltests durchgeführt.
Der Backend-Gesamtlauf hat 758 von 760 Tests bestanden. Die zwei bestehenden
Butcher-Skillbaum-/Schadensvergleichsfehler bleiben offen.

Der gemeinsame Stand ist lokal auf `dev` unter `0b0befd` integriert. Offene
Dash-/Animationsarbeiten sind auf `codex/feature-combat-polish` separat gesichert.
Ein Push des Integrationsstands ist noch nicht erfolgt. Ältere Abschnitte unten
sind historische Zwischenstände und werden durch diesen Abgleich aktualisiert.

## Trefferpassiven: installiert und geprüft – 31. Oktober 2026

Elementarenergie 32, Gefrierbrand 54 und Lähmung 84 sind am serverseitigen Trefferablauf angeschlossen und mit Sicherung im Spielprojekt installiert. 60 gezielte Backendtests und 16 native Testgruppen bestanden; alle 16 Gruppen auch im installierten Spielprojekt. Persönliche Spielabnahme bleibt offen. Elementarenergie zählt eigene Angriffsaktionen und wirkt nach dem Treffer; Lähmung betrifft tatsächlich getroffene Elektroziele, ohne Überspringen; Gefrierbrand addiert die Einfrierchance, gibt den Eisbonus und bindet seine beiden festen DoT-Ticks an das tatsächliche Einfrieren. Bosse erhalten weder Einfrieren/Paralyse noch den daran gebundenen Gefrierbrand-DoT. Installation: tmp/target-passives-installed.json.

Nächste Arbeit: Einzelangriffe mit Lebensraub, Abwehrsenkung, Fesselung und Aggro; bereits beschlossene aktive Sondermechaniken; danach Flächen-/Mehrfachangriffe. Bewegungsumbau, Begleiter, Gruppen und vollständige Sonderressourcen bleiben zurückgestellt. Die älteren Abschnitte darunter dokumentieren frühere Zwischenstände.


## Direkte Spielanbindung bestätigter Passiven – 31. Oktober 2026

Nach Werteklärung unmittelbar nativ umgesetzt: Wiederaufladung 5/8/12 Sekunden,
permanentes Ausbrennen mit 4–40 M-Angriff und ausdrücklich erlaubtem tödlichem
HP-Verbrauch 18–72 alle 1,5 Sekunden sowie Adrenalin, Erwachen,
Überlebenswille und Ewiger Sieger mit ihren gespeicherten Angriffsauslösern.
60 gezielte Backend-/Kompatibilitätsfälle und 15 native Gruppen bestanden,
15 Gruppen auch im installierten Zielprojekt. Mit Sicherung übernommen;
persönliche Spielabnahme offen. Zusammen mit Opfergabe sieben der ursprünglich
24 Sonderpassiven angeschlossen, 17 verbleiben. Begleiter und vollständige
Sonderressourcen bleiben zurückgestellt. [Ausführungsstand](docs/skill-system-audit.md).

## Skill-Lernregeln vom 31. Oktober 2026

Die bestätigte Viertel-/Hälfteregel ist im Klassenkatalog, der serverseitigen Lernprüfung und der Skillbeschreibung umgesetzt. Direkte Nachfolger benötigen zum Einstieg nur Rassenskill 1; andere Nachfolger ein aufgerundetes Viertel ihres Vorgängers. Ausbau über die eigene Hälfte verlangt die aufgerundete Hälfte des Vorgängers. Einstufige Nachfolger bleiben bei der ersten Freischaltschwelle lernbar. Der Tooltip zeigt Voraussetzungen und Kosten ausdrücklich für den nächsten Rang; vorhandene Charakterlevel bleiben zusätzliche Bedingungen. Bestehende Ränge werden erhalten. Details und Beispiele: [Skill-Lernregeln](docs/skill-learning-rules.md). Anschließend folgen die offenen Skillwerte, danach die unvollständigen Passiven.

## Aktueller Abgleich – 30. Oktober 2026

Skills bleiben Hauptfokus. Die ältere Übersicht vom 29. Oktober unten ist ein Verlaufsstand. Aktuelle technische Einzelheiten und die Trennung zwischen installiert und vorbereitet stehen in [Frontend-Stand](docs/frontend-level.md).

Anschließend vom Nutzer freigegebenen Neustart durchgeführt: Schildskill-Anbindung, Skillplatz-Tausch, Item-Infobox und Questbeute-Korrektur mit Sicherung und Hashprüfung installiert. Backend bereit, Dedicated auf UDP 7777, Editor wieder in der Charakterauswahl. Die folgenden „vorbereitet“-/„noch nicht eingespielt“-Hinweise dokumentieren den vorherigen Stand und sind durch diese Installation überholt. Gemeinsame Spielabnahme folgt.

Neu vorbereitet: vom Nutzer akzeptierte Schildansturm-Vorschau und Quinn-Retargets; Angriff 06 für Ritter-Skills #19/#55/#94, Ansturm für #23/#95. Native Anbindung mit vorläufig fünf Metern Ansturmreichweite und spätem Einzelzieltreffer sowie Korrektur des Tauschs zweier belegter Skillplätze. 71 Backendtests und 16 native Gruppen bestanden. Assets als getrennte Dateien im Spielprojekt; native Anbindung, Hotbar-Korrektur und die zuvor vorbereitete Item-Infobox/Questbeutesperre noch nicht eingespielt. Ritter-Waffen-Auto-Attacks sowie Abwehr-/Aggro-/Benommenheits-Zusätze bleiben offen. Kein Spielneustart durch diese Arbeit.

Anschließende fachliche Aufteilung: **Chat** ist eine eigene Karte; **Soziale Funktionen** umfasst Freunde, Blockliste, Gruppen/Partys, Gilden und weitere Verbände. Gruppenweite Buff-Empfänger und Integration gehören zur Gruppendynamik dort; Buffwerte, Dauer und Stapelregeln bleiben beim Skillsystem. Netzwerk-Synchronisation liefert die gemeinsame technische Übertragung. **Charakteranimationen** umfasst Grundbewegungen und allgemeine Zustände; **Skillanimationen und Effekte** umfasst konkrete Skillgesten, VFX und deren Wirkzeitpunkt-Integration. Gemeinsame Animationsfamilien dürfen viele Skills bedienen; keine Forderung nach 261 einzigartigen Clips. Beide Animationsbereiche waren bereits begonnen und bleiben In Progress, ohne neue Assetarbeit durch diese Aufteilung.

Offener Skillsystem-Kern: restliche Ausführungen/Sonderwirkungen, allgemeine Flächen-/Mehrzielregeln, besondere Angriffs- und Bewegungsmuster, weitere Zustands-/Supportwirkungen, Sonderressourcen/Toggle/Tarnung, Sonderpassive, Ausführungsbedingungen und Abnahme je begrenztem Paket. Gruppen-/Pet-Grundlagen und Darstellung sind benannte Integrationsabhängigkeiten, keine pauschale Pflicht für eine reine Single-Target-Version. Ältere Zählungen mit 114 Grundlagen und der Buffbericht vor den Jäger-Sonderwirkungen sind keine neue aktuelle Gesamtquote.

**Spawnsystem bleibt eigenständig für Monster und Ressourcen:** gemeinsame Zuständigkeit für Spawnpunkte/-gebiete, Verteilung, Mengenlimits und Wiedererscheinen nach Tod beziehungsweise Abbau. Gegnerwerte und Verhalten gehören zum Monstersystem, Abbau und Ertrag zu den jeweiligen Sammel-/Berufssystemen. Ressourcen-Spawns sind als späterer Umfang notiert, nicht bereits implementiert.

GitHub-Karte „Monster und Begleiter“ aufgeteilt: **Monster einschließlich Gegner-KI** behält den begonnenen Gegnerumfang und Status In Progress. Die separate Gegner-KI-Karte wurde nach Übernahme ihrer Fortschritte und offenen Punkte archiviert. Version 1 bezeichnet die Kreaturenbasis, Version 2 den noch nicht vollständig abgenommenen KI-Umfang aus Bewegung, Wahrnehmung, Verfolgung, Angriff und Rückkehr. **Begleiter** ist eine eigenständige Karte mit Status Todo und Priorität Später für Taming, Besitz/Bindung, Beschwörung, Steuerung, Begleiter-KI, Leveln und Speicherung. Spawns und Kampf bleiben eigene verbundene Bereiche. **Bossmechaniken** stehen als geplanter Unterbereich bei **Dungeons und Instanzen**; Boss-Actors nutzen weiterhin Monster-/Kampfgrundlagen. Gemeinsame technische Bausteine dürfen wiederverwendet werden. Die Vorfahren-Astralfiguren bleiben eine Skillwirkung und zählen nicht als fertiges Begleitersystem. Keine neue Implementierung durch diese Umordnung.

- **Kampf und Bedienung:** Gemeinsamer Single-Target-Schadenspfad, Treffer/Ausweichen/Block/Durchdringung/Crit, persönliche Schadenszahlen sowie Zielerhalt bei Skill-Klick, automatische Zielwahl und Annäherung installiert. Nutzer bestätigt Zielauswahl und Schadensdarstellung. Genauigkeitsbonus maximal 50 Prozentpunkte, Ausweichen 60 Prozent; DoTs und Supporteffekte können nicht kritisch sein.
- **Jäger:** Präzisions-Crit, Giftpfeil samt Debuff/Ticks und Vorfahren-Zusatzpfeile im Spiel geprüft. Vorfahren wirken 12 Sekunden bei 90 Sekunden Cooldown, zwei Zusatzpfeile mit 12–120 Grundschaden; wechseln mit dem eigenen erfolgreichen Auto-Attack das Ziel. Salvenverteilung, Schock und Entzug implementiert; vollständige persönliche Sonderwirkungsabnahme bleibt offen. Kettenschuss, Gebundener Schuss, Bewegungsskills, allgemeine Flächenangriffe und finale Animationen/VFX fehlen weiterhin.
- **Dev-Map:** Erweiterte Nutzer-Map gespeichert; Lager, Skillfreischaltung, Verkauf und DPS-Puppen angeordnet. DPS-Ergebnisse bleiben nach drei Sekunden ohne Treffer stehen, erst der nächste Treffer beginnt eine neue Serie. Drei Level-50-Cubes mit Wolfskalierung, ein aggressiver und zwei neutrale Gegner; Verfolgung, Stadt-/30-Meter-Abbruch, schnelle Regeneration, Tod und Respawn im Spiel bestätigt. Navigation und reguläre Spawngebiete bleiben offen.
- **Items und Händler:** Gleiche Bilder in Inventar/Lager/Hotbar und korrigierte Ziehvorschau vom Nutzer bestätigt. Verkauf gegen Gold und Verkaufssperre für Questitems funktionieren. Kaufen, frei wählbare Verkaufsmenge, Bestätigung und UI-Politur fehlen.
- **Nur vorbereitet, noch nicht installiert:** Stabile Item-Infobox beim Hover und Entfernung des unbedingten Wolfschwanz-Testdrops. Echte Questgegenstände bis zur passenden aktiven Questprüfung zentral von Drop/Aufheben ausgeschlossen; vorhandene Items bleiben erhalten. Das allgemeine Questsystem existiert noch nicht.

Prüfstand: aktuelle Version kompiliert, 14 native Unreal-Testgruppen bestanden; letzte gezielte Backendrunde 70 erfolgreiche Tests. Keine Aussage über eine vollständig grüne Gesamtsuite. GitHub-Projektpflege aktualisiert 14 betroffene Karten; vier tatsächlich begonnene Bereiche von Todo nach In Progress korrigiert. Damit acht In-Progress-Karten: bestehende Arbeit sichtbar lassen, keine neuen unabhängigen Bereiche anfangen, zuerst begrenzte Umfänge abschließen. Kein Code-Push und kein Spielneustart durch dieses Update.

Nach anschließender Zusammenführung der Gegner-KI in Monster sind es sieben aktive In-Progress-Bereiche. Die archivierte KI-Karte ist keine zusätzliche laufende Baustelle.

Nächste Reihenfolge: vorbereitete Item-/Questbeute-Korrektur beim nächsten freigegebenen Neustart einspielen und gemeinsam prüfen; danach den Jäger-Restumfang konkret begrenzen und vorhandene Sonderwirkungen gezielt abnehmen. Erst anschließend die nächste Mechanik auswählen. Ein kleiner Händler-Kaufablauf oder drei Testquests bleiben mögliche spätere Pakete, keine parallel begonnene Arbeit.

## Aktueller Abgleich – 29. Oktober 2026

Item-Durchsicht für den aktuellen Spielumfang anschließend vom Nutzer abgeschlossen. Trankwerte, Wiederbelebungsrollen, Material-/Steinbereinigung, englische Rüstungstexte und NPC-Verkaufspreise sind für diese Runde abgestimmt; Itembestand nach Entfernen der drei Holzvorlagen 609. Berufe/Crafting, CS-Inhalte, Umhang-Feinschliff und spätere Inhalte sind keine Blocker des nächsten Arbeitsschritts. Weiterer Spielanschluss ist von der abgeschlossenen Daten-/Regeldurchsicht zu unterscheiden. Maßgeblich: aktueller Abschnitt in [Item-/Quelldatenprüfung](docs/main-data-review.md).

Gemeinsamer Spieltest nach der Installation: Nutzer bestätigt, dass im Todeszustand Bewegung, Skills und Lager/Interaktionen gesperrt bleiben, auch nach Wechsel zu Schurki und Rückkehr zum toten Charakter. Wiederbeleben funktioniert; XP von 4,18 auf 3,68 Prozent entspricht genau einem Abzug von 0,5 Prozentpunkten über diesen Ablauf. Testkreatur und steckende Pfeile despawnen gemeinsam. Bekannte Abweichung: Nach erneutem Einloggen ist die Kamera im Todeszustand drehbar; der Nutzer toleriert dies für den aktuellen Arbeitsstand. Kein Fix oder neues Kameraverhalten dadurch beauftragt. Buffentfernung, vollständiger Ressourcenabgleich und Mehrclientfälle sind durch diesen Testbericht nicht zusätzlich abgenommen.

Skillsystem bleibt Hauptfokus. Die folgenden älteren Tagesnotizen dokumentieren Zwischenstände; für den aktuellen Aufgabenstatus ist weiterhin das [GitHub-Board](https://github.com/users/MartinKruess/projects/7) führend.

- **Jäger:** Sechs Pfeilangriffe #37/#51/#86/#88/#97/#121 samt Autoangriffen an tatsächlichen Projektiltreffer angeschlossen; Feuerpfeil und drei weitere individuelle Pfeileffekte vorhanden. Salve vom Nutzer im Spiel positiv getestet. Spezialwirkungen und Flächenverteilung sind damit nicht vollständig abgeschlossen; Kettenschuss und Gebundener Schuss wegen ihrer Komplexität vorerst zurückgestellt.
- **Buffs:** Gemeinsamer Wertebuffpfad auf dem Anwender und HUD-Buffleiste vorhanden. Bewegungseffekt gelb, körperlicher Angriff rot, körperliche Verteidigung orange als abgestimmte Arbeitsstände angebunden; Feinschliff später. Magische Angriffs-/Schutzvarianten bleiben offen. Gruppenweitergabe bleibt ein eigener Schritt.
- **Tod und Respawn:** Spieler-Todeszustand mit Animation, verzögertem grauem Bildschirm, 0,5 Prozent einer Level-XP-Strecke Verlust, möglichem Levelverlust, Entfernung aktiver Buffs und Wiederbelebung am registrierten Punkt beziehungsweise Hauptspawn mit vollen HP implementiert. Todesstatus wird gespeichert. Nutzer bestätigt XP-Abzug, Wiederbeleben sowie Testkreatur-Despawn/Respawn; Wiederanmeldung im Todesstatus und Mehrclientfälle bleiben zu prüfen. Gemeldete Eingabe-/Interaktionslücken und steckende Pfeile beim Kreatur-Despawn sind im Repository korrigiert; diese Folgekorrekturen erst beim nächsten freigegebenen Neustart übernehmen und gemeinsam testen. Kein Neustart durch diesen Checkpoint.
- **Bilder und Animationen:** 90 Skillbilder zugeordnet, davon 85 im Installationsnachweis; fünf weitere beim nächsten Installationsschritt übernehmen. 14 neue FBX-Quellen gesichert, auf Quinn retargetet und als Kandidaten geprüft; noch keine automatische Gameplayfreigabe.
- **Datenpflege:** 558 weitere ersetzte Sicherungen oder identische Kopien entfernt; `data` jetzt 1.394 Dateien einschließlich Prüfbericht. Nicht ersetzte Mechaniken, offene Vorhaben und benötigte Testeingaben erhalten. Nachweise im [Bereinigungsbericht](data/reports/data-version-cleanup-20261029.json). Historische Berechnungen sind keine aktuellen Live-Werte.

### Nächste sinnvolle Schritte

Teststart inzwischen freigegeben und erfolgt: Todes-/Eingabekorrekturen, Pfeilbereinigung und alle 90 Icons sind mit Sicherung und Hashprüfung installiert. Zwölf native Testgruppen bestehen direkt im Spielprojekt. Backend, Spielserver und Editor wurden für die gemeinsame Abnahme gestartet. Die oben erwähnten Installationsvormerkungen sind damit erledigt; persönliche Spielprüfungen bleiben offen.

1. Die jetzt installierten Korrekturen gemeinsam prüfen: Tod, Interaktionssperre, normales Menü, Wiederanmeldung tot, einmaliger XP-Verlust, Buffentfernung, Respawn und Pfeil-Despawn. Bereits gemeldete Fehler vor weiteren Anschlüssen abschließen.
2. Nach Nutzerentscheidung vom 29. Oktober Kettenschuss und Gebundener Schuss wegen ihrer Komplexität vorerst zurückstellen. Nach der Fehlerprüfung zunächst einen einfachen Skill mit klar begrenzter Wirkung gemeinsam auswählen und anbinden. Neue Animationskandidaten nur nach konkreter Eignungsprüfung verwenden; besondere Bewegungs-/Fesselmechaniken und spätere Armbrustvarianten bleiben für eine spätere Runde.
3. Nach dem begrenzten Skillpaket den Gegner-Kampfkreislauf ausbauen: zuerst eine einfache Gegner-KI auf der vorhandenen Kreaturenbasis, dann reguläre Spawnregeln und Fortschritt/Belohnungen. Der funktionierende Testrespawn ersetzt kein vollständiges Gebiets-Spawnsystem.

Keiner der großen Bereiche ist durch diese Teilfortschritte insgesamt abgeschlossen. Mehrclient-Abnahmen, weitere Skillmechaniken, Ausrüstung und spätere UI-Überarbeitungen bleiben ausdrücklich offen. Die letzte vollständige lokale Backendprüfung hatte 575 erfolgreiche und dieselben 87 bereits vor der Bereinigung fehlschlagenden Tests, darunter Sandbox-Netzwerkfehler; keine Behauptung einer vollständig grünen Suite.

## Bisherige Arbeitsnotizen

29. Oktober 2026: Auf Nutzerhinweis zum rückwärts durch den Körper reichenden Pfeil/Effekt den sichtbaren Austritt überarbeitet. Replizierte Abschussebene; Pfeilmodell wird während der ersten 80 cm Vorwärtsflug sichtbar freigegeben, Flammen/Fäden/Funken bleiben vor der Abschussebene. Nutzeridee der Luftschlange umgesetzt: drei Referenzeffekte bauen sich kompakt während ihrer vorhandenen Castzeit auf, beim Loslassen wächst die Spur mit dem Vorwärtsweg; ab voller Länge folgt auch das hintere Ende dem Pfeil. Keine pauschale Änderung auf 300 ms und keine neue Charakter-/Bogenanimation. Fünf native Gruppen bestanden; kompakter Aufbau und voller Flug separat gerendert. Vierzehn Dateien mit Sicherung und Hashvergleich installiert, Editor/Testserver wieder zur Charakterauswahl gestartet; persönliche Spielabnahme steht aus.

29. Oktober 2026: Drei Jäger-Effekte nach gemeinsamer Bildvorlage implementiert und installiert: Präzisionsschuss #86 mit geraden goldweißen Fäden und kreuzförmig funkelnden Partikeln; Schockschuss #97 mit blauen verzweigten Entladungen; Verstärkter Pfeil #121 mit drei räumlichen goldenen Spiralen. Schocktreffer folgt der getroffenen Kollisionsfläche in drei Richtungen, nach Nutzerkorrektur etwa 15 cm je Ast mit kräftigerem Lichtkern. Lokale Kosmetik über instanzierte Lichtfäden, replizierter Stil und tatsächlicher Einschlagpunkt; keine Paralysewirkung. Feuerpfeil bleibt erhalten. Fünf native Gruppen und echte D3D12/SM5-Flug-/Treffervorschau geprüft; zwölf Dateien/Assets mit Sicherung und Hashvergleich installiert. Editor/Testserver neu gestartet, persönliche Abnahme dieser drei Effekte steht aus.

29. Oktober 2026: Fernkampfreichweiten auf zugewandte Kollisionsfläche umgestellt, statt Distanz zur Zielmitte. Magie 10 m, aktueller Jäger-/Bogentest 12 m für Autoangriffe und sechs Angriffsskills. Armbrust als separater 10-m-Wert vorbereitet; Waffen-/Armbrustspielpfad weiterhin separat anzuschließen. Gemeinsame Prüfung berücksichtigt lebendes Ziel, sichtbare Trefferfläche und Hindernisse; Magieskills richten die initiale Flugkurve ebenfalls zur Oberfläche. Fünf native Gruppen bestanden, inklusive großer Zielkörper und exakter 10-/12-m-Grenzen. Elf Dateien mit Sicherung und Hashvergleich installiert, Editor/Testserver neu gestartet. Feuerpfeil wurde zuvor vom Nutzer im Spiel als funktionierend bestätigt.

29. Oktober 2026: Feuerpfeil #51 als erster Effekt-Test implementiert und installiert: eigene prozedurale Flammenmaterialien, kurze ausglühende Flugspur, Funken und kleiner Oberflächenstoß beim Einschlag. Nur #51 nutzt den replizierten Feuerstil; die Kosmetik läuft lokal, erzeugt keinen zusätzlichen Schaden und endet kurz nach dem Treffer. Der Pfeil bleibt wie bisher 20 Sekunden stecken. Drei native Gruppen bestanden und tatsächliche D3D12/SM5-Darstellung separat geprüft. Zwölf Dateien/Assets mit Sicherung und Hashvergleich installiert; Testserver/Editor neu gestartet. Persönliche Sichtabnahme steht aus. Details in docs/frontend-level.md.

29. Oktober 2026: Jäger-Pfeilablauf implementiert und installiert: Entzugspfeil #37, Feuerpfeil #51, Präzisionsschuss #86, Salve #88, Schockschuss #97 und Verstärkter Pfeil #121 sowie Jäger-Autoangriffe verwenden SM_Arrow_Atlas. Serverseitiger Oberflächentreffer, etwa 5 cm Einstecktiefe, Befestigung am getroffenen Objekt und 20 Sekunden Verbleib; versetzte Zielpunkte auch bei gleicher Schussposition. Salvenpfeile kollidieren nicht miteinander. Cast/Mana/Cooldown und physischer Schaden angeschlossen. Sonderwirkungen, Feuer/VFX, Salven-Flächenverteilung und Bewegungsskills #53/#63 bleiben offen. Acht native Testgruppen und 38 Backendtests bestanden. Persönliche Sichtabnahme des Fluges steht aus. Vorgemerkte HUD-Korrektur mit installiert: Buffleiste eine UI-Einheit höher (Abstand 2), Reihenabstand 2, horizontal weiterhin 6.

29. Oktober 2026: Nutzer hat Pfeil und Armbrustbolzen nach genauer Nahansicht ausdrücklich visuell abgenommen. Für den ersten späteren Einschlagtest sollen Pfeile/Bolzen 20 Sekunden stecken bleiben. Einstecktiefe noch gemeinsam justieren: Nutzer erwägt etwa zehn Zentimeter hinter der getroffenen Oberfläche/Hitbox und fragt nach dem Verhalten an großen Bossen. Flugziel im Körperinneren und sichtbarer Stopp an der Oberfläche getrennt behandeln; Einschlag-/Befestigungslogik ist weiterhin noch nicht implementiert.

29. Oktober 2026: Auf Nutzerauftrag texturierte Pfeilfamilie aus dem bereitgestellten Übersichtsatlas gebaut. Neue Assets unter /Game/Combat/Projectiles/Arrow/Atlas: SM_Arrow_Atlas (80 cm, offene Bogennocke, 3540 Dreiecke) und SM_Bolt_Atlas (45 cm, flacher Abschluss, 3444 Dreiecke). Beide teilen fünf Materialien für Holz, Stahl, Bronze, Wicklung und beidseitige maskierte Federflächen; je drei LODs mit Zielanteilen 100/35/12 Prozent. Atlasoriginal unverändert in unreal/ArtSource/Arrow/Atlas/ArrowAtlas_Original.png gesichert, Farb- und lineare Datenansicht als zwei Texturen importiert. Shader wählen die benötigten Atlasbereiche über UVs, inklusive korrekter V-Ausrichtung beim OBJ-Import. Federkontur aus der zugehörigen Farbfläche abgeleitet, da das separate Maskenfeld im Übersichtsbild nicht pixelgenau registriert ist; Normalfelder nur mit geringer Stärke genutzt, keine verifizierten Bakes behaupten. Quellen und Generator unreal/BuildAtlasArrow.py, LOD-Abschluss unreal/FinalizeAtlasArrow.py, Öffnen unreal/OpenAtlasArrows.py. Finale Staging-Erzeugung mit echtem Rendering ohne Materialfehler nach Beginn des neuen Materialaufbaus geprüft (tmp/arrow-atlas-final-verified.log). Neun Assets mit Sicherung und Hashvergleich installiert, im laufenden Editor neu geladen und Pfeil-/Bolzentabs geöffnet. Maße, Materialzuordnung und LOD-Erzeugung geprüft; persönliche Sichtabnahme steht noch aus. Anschlüsse für Flug, Schaden und Steckenbleiben weiterhin offen; keine pauschale Umsetzung aller Bogenskills dadurch behaupten.

28. Oktober 2026: Basispfeil auf Nutzerwunsch für Nahansicht verfeinert, separat als /Game/Combat/Projectiles/Arrow/Refined/SM_Arrow_Refined gespeichert und im laufenden Mesh-Editor geöffnet. Dunkles Holz mit UV-gebundener prozeduraler Maserung (kein Schwimmen beim Bewegen), geschwungene dreidimensionale Federn mit Federästen/Rillen, Fadenwicklungen, Bronze-Zierringe, gespaltene Metallnocke und doppelt angeschliffene Spitze mit Bronzeeinlage. 80 cm, +X und hinterer Ursprung bleiben erhalten; 8916 Dreiecke in Nahansicht, drei LODs mit Zielanteilen 100/25/8 Prozent. Import, Materialslots und Maß geprüft, Shader in der realen Editoransicht dargestellt. LOD-Erzeugung in separatem vollständigem Editor erfolgreich; nicht im Commandlet oder während PIE ausführen. Generatoren: unreal/BuildRefinedArrowModel.py, unreal/RefinedArrowGeometry.py, unreal/FinalizeRefinedArrow.py; Öffnen: unreal/OpenRefinedArrow.py. Quellen unreal/ArtSource/Arrow/Refined, Assets zusätzlich im FrontendApiHost. Nachweise tmp/arrow-refined-build.log und tmp/arrow-refined-lods-full.log. Das spätere Steckenbleiben in Puppen/Gegnern ist weiterhin ein eigener Gameplayanschluss und noch nicht implementiert.

28. Oktober 2026: Originaler Basispfeil erstellt und im Spielprojekt gespeichert: /Game/Combat/Projectiles/Arrow/SM_Arrow_Base, sechs getrennte Materialien, 780 Dreiecke, Länge 80 cm, Vorwärtsrichtung +X, Ursprung am hinteren Ende und Spitze bei X=80. Holzschaft, facettierte Stahlspitze, Bindungsringe, zwei petrolfarbene und eine elfenbeinfarbene Feder. Generator unreal/BuildArrowModel.py und editierbare OBJ-/MTL-Quelle unreal/ArtSource/Arrow; Unreal-Assets zusätzlich im isolierten FrontendApiHost. Importmaß und Materialzuordnung geprüft, sieben neue Assets mit SHA256-Abgleich ins Spielprojekt kopiert, im Static-Mesh-Editor geöffnet und dargestellt. Noch keine Anbindung an Bogenangriffe oder Skills; Trefferkollision und Flug kommen im Projektilablauf hinzu. Keine Charakteranimationen verändert. Nachweis: unreal/FrontendApiHost/Saved/arrow-model-build.json und tmp/arrow-model-build.log.

Nächster Neustart, ausdrücklich nicht sofort: Buffleiste gegenüber dem aktuell installierten Stand eine UI-Einheit höher (oberer Abstand 3 → 2). Horizontaler Abstand bleibt sechs; Abstand zwischen erster und zweiter Buffreihe künftig zwei statt sechs UI-Einheiten. Noch nicht installiert.

HUD-Feinschliff erneut beauftragt: Beide Buffreihen um genau drei UI-Einheiten nach unten versetzt (oberer Abstand 0 → 3). Build bestanden und nach Nutzerfreigabe mit Sicherung/Hashprüfung installiert (tmp/buff-offset-install-backup-20261028-232410). Vorher keine aktive Charaktersitzung; anschließend Server und Charakterauswahl neu gestartet. Nutzer hat den zusätzlichen Skillschaden des Druiden im Spiel anhand der Treffer bestätigt. Mana-Nachkommastellen sind bislang absichtlich sichtbar, keine Rundungsänderung beauftragt. F7 ist als oberer Hotbarplatz 7 gebunden; gemeldeten Editor-Eingriff noch nicht reproduziert.

28. Oktober 2026: Gemeinsamer Ausführungspfad für Werte- und Schadensbuffs installiert, zunächst ausschließlich auf den Anwender. 40 definierte Buffs unterstützt, davon 35 aktuell Klassen zugeordnet und fünf unzugeordnete Reserven. 18 weitere Buffeinträge benötigen eigene Mechaniken oder fehlende Katalogdaten; vollständiger Stand in data/reports/buff-runtime-coverage.json. Gruppenweitergabe und Radius bleiben der nächste separate Schritt. 42 reale Klassen-/Buffkombinationen nativ geprüft, einschließlich Kosten, Erneuerung, Ablauf, Stapeln verschiedener Buffs und Wiederherstellung. Bewegungspunkte bleiben absolute cm/s; Angriffstempo verwendet die vorhandene Backendkurve auch beim bestehenden Magie-Autoangriff. Details und Nachweise in docs/frontend-level.md.

28. Oktober 2026: Buffanzeige unter dem Charakterfeld implementiert und nativ geprüft; nach Mockup höher/rechts eingerückt, 32×32, zwei Reihen à acht, 6 Einheiten Abstand. Gemeinsame Anzeige der 16 kürzesten aktiven Buffs, nach Ablaufzeit sortiert; erneutes Buffen sortiert neu. Hover mit laufender Restdauer, nicht wegklickbar. Persönliche Sichtabnahme der neuen Anordnung noch offen; Details im [Frontend-Stand](docs/frontend-level.md).

28. Oktober 2026: Flinke Füße #191 als erster aktiver Buff für den Anwender implementiert und nativ geprüft. Gelernte Stufe gibt +1/+5,5/+10 cm/s auf Gehen und Laufen, zehn Minuten Dauer, Cast/Mana/Cooldown und gespeicherte Restdauer. Gruppenweitergabe bleibt nach ausdrücklicher Abstimmung später. Persönliche Sichtprüfung noch offen; Details im [Frontend-Stand](docs/frontend-level.md).

28. Oktober 2026: Quest-Testwürfel für die Skillfreigaben ab Level 10/40 implementiert; dauerhafte Abschlüsse je Charakter über den Dedicated-Save, unmittelbare Sichtbarkeit im Skillbaum, keine geschenkten Ränge/SP. Backend- und native Kernprüfungen bestanden, persönliche Sichtabnahme noch offen. Flinke Füße als erster Buff anschließend gemeinsam festlegen; noch keine Buffwirkung implementiert. Details im [Frontend-Stand](docs/frontend-level.md).

Aktueller abgenommener Stand am 27. Oktober 2026: Inventar/Lager Version 1 einschließlich Komfortbedienung; Hotbar Version 1 mit Itemverbrauch, tatsächlich ausführbaren Energieschlag #36/Dunkler Impuls #232 und Skill-Cooldownanzeige. Farben, erster Kampfablauf und die anschließende Korrektur für Drudis grünen Energieschlag/Cooldownanzeige sind als Arbeitsstand abgenommen. Das gesamte Skillsystem bleibt In Progress. Erste ausgewählte Spell-Runde: Luminus #231, kristallisierte Wassersphäre #68, Kugelblitz #69, Windschlitzer #221 und Feuerball #49; Seelenqual #104 optional. Jäger und Nachtjäger folgen später gemeinsam. Grenzen und Testnachweise: [Frontend-Stand](docs/frontend-level.md).

Stand: 27. Oktober 2026. Der führende Aufgabenbestand für das Frontend ist [Celest Abyss-UE auf GitHub Projects](https://github.com/users/MartinKruess/projects/7). Dort stehen die aktuellen Checklisten und Status. Diese Datei dient als Einstieg zu den Fachnotizen; ihre Themenliste ist keine zweite Statusliste. Der vereinbarte Inventar-/Lagertest ist als Version 1 abgeschlossen; nächster geplanter Schwerpunkt ist das bestehende Skillpaket.

Entwicklungsstart laut Nutzerwunsch: Mit der bereits eingerichteten lokalen Testanmeldung automatisch bis zur Charakterauswahl starten; der Nutzer wählt seinen Charakter selbst. `unreal/StartDevelopment.ps1` verwendet dafür standardmäßig `Selection`. Zugangsdaten ausschließlich aus der vorhandenen lokalen Testdatei über den normalen Login-Ablauf verwenden, nicht ausgeben oder ins Repository kopieren. Nicht automatisch einen Charakter betreten und keine aktive Spiel-Sitzung für eine Anmeldung unterbrechen.

Boardablauf nach Nutzerklärung vom 31. Oktober 2026: Todo → In Progress → Version für den aktuellen Entwicklungsumfang, mit laufenden lokalen Tests. PERMA umfasst dauerhaft gepflegte Bereiche; es bedeutet weder bereits begonnen noch fertig. „Version“ bezeichnet den umgesetzten, lokal beziehungsweise im Editor geprüften Stand mit ausdrücklich offenen späteren Erweiterungen. Für die spätere Cooking-/Serverphase ist Version der Vorrat der zu prüfenden Systeme: Version → Testing → Done bei bestandener Abnahme der bereitgestellten Client-/Server-Version; bei bestätigten Fehlern Testing → Error → Behebung → Testing. Error ist kein Pflichtschritt. Lokale Entwicklungstests bleiben Teil der laufenden Arbeit; Testing hält nicht dauerhaft jeden erst später notwendigen Ausfall-/Auslieferungstest. Nach Änderungen an beteiligten Systemen folgt eine abschließende Regression. Das Frontend bleibt derzeit lokal und wird durch die Boardpflege nicht gepusht.

Abmelden/Charakterwechsel sowie Weltbeitritt/Laden/Speichern stehen für den aktuellen Umfang in Version. Bestätigte lokale Spieltests einschließlich Charakterwechsel im Todesstatus bleiben erledigt. Spätere Mehrclient-/Speicher-/Netzwerkstörungsprüfungen werden bei Weltbeitritt/Laden/Speichern zentral geführt und von Abmelden/Charakterwechsel referenziert. Vollständiger Clientneustart im Todesstatus sowie Cooking, eigenständige Client-/Server-Builds und Mapwechsel außerhalb des Editors bleiben für die spätere Serverabnahme offen; keine ungetesteten Fälle nachträglich abhaken.

Nach interner Serverabnahme später Alpha- und Beta-Runden mit Spielern und abschließend eine finale Version vorsehen. Ein separates Test-/Releaseboard ist dafür eine spätere Option, noch kein jetzt anzulegendes Board. Entwicklungshistorie und abgenommene Karten erhalten beziehungsweise archivieren, nicht löschen. Die genauen späteren Versions-/Spaltennamen vor ihrem Einsatz abstimmen; die beispielhaft genannten drei Monate sind kein zugesagter Termin.

## Nächste Planungsschritte

Abgeschlossen: **Inventar und persönliches Lager, Version 1 einschließlich Komfortbedienung**. Aufheben, Teilen, Stapeln, Verbrauch, Gold-/Itemtransfers, charaktergebundene Speicherung und Wiederanmeldung sind abgenommen. Auch Lager-Doppelklick in beide Richtungen, Mengenwahl und Aufräumen sind vom Nutzer bestätigt. Technische Grenzfall- und Revisionsprüfungen bestehen. Wegwerfen mit Itemregeln, Belegung bei Bestand 0 und weitere Optik folgen später. Details: [Inventar-/Lagertest](docs/inventory-test-slice.md).

Aktueller Schwerpunkt: **Skillsystem**, Mechanik für Mechanik mit Sichtprüfung im Spiel. Nutzbarer erster Projektilpfad: Energieschlag #36 für Luminet/Heiler/Druide und Dunkler Impuls #232 für Ritualist. Numerische Rang-/Klassenwerte aus dem Katalog, Cast, Mana und Cooldown am erfolgreichen Castende, kostenloser Abbruch bei Bewegung oder ungültigem Ziel/Mana, Schaden beim echten Treffer. Native Prüfung und Nutzerabnahme des ersten Spielpfads bestehen. Noch kein vollständiges aktives Skillpaket, keine allgemeine Buff-/Begleiter-/PvP-Umsetzung.

Auto-Attacks: 6 cm Kern, 11 m/s, 1,1 Angriffe/s; Rechtsklick schaltet dauerhaftes Angreifen ein/aus. Energieschlag/Dunkler Impuls: 12 cm Kern und 8 m/s. Vorläufig 10 m Zielreichweite, höchstens 15 m tatsächlicher Verfolgungsweg. Kräuterkundler/Druide grün, Ritualist dunkel/silbrig, Luminet weiß-violett, Heiler bläulich. Farben sind als Arbeitsstand akzeptiert, obwohl kleine schnelle Strukturen schwer erkennbar bleiben. Die fehlerhafte Druide-Zuordnung wurde einschließlich Klassenalias korrigiert. Materialien und Nutzerreferenz unter `unreal/VFX/References/`; genauere Fachnotizen im Frontend-Stand.

Hotbar Version 1: Zahlenreihe und F-Reihe/Klicks aktivieren zugewiesene unterstützte Skills beziehungsweise Items. Skillgebundene Cooldowns zeigen Restsekunden, Abdunklung und Balken und bleiben beim Verschieben erhalten; Mana-Mangel dimmt ebenfalls. Neue Belegungen standardmäßig unverschlossen. Noch offen: weitere Skills/Sonderzustände, Item-Cooldownanzeige, Belegung bei Itembestand 0, Cooldowns über Wiederanmeldung. Skillmechanik bleibt Zuständigkeit des Skillsystems.

Die gemeinsam ausgewählte erste Spell-Runde umfasst Luminus #231, kristallisierte Wassersphäre #68, Kugelblitz #69, Windschlitzer #221 und Feuerball #49; Seelenqual #104 ist vorerst optional. Luminus braucht noch eine eigene Gestaltungsentscheidung: vergrößerter Energieschlag oder eigener Effekt, derzeit nicht festgelegt. Jäger- und Nachtjäger-Skills später gemeinsam angehen. Nachtjäger/Seelenjäger wurde in der ausgegebenen Liste unter dem alten technischen Label Beschwörer/Summoner geführt; die zehn dort genannten Angriffe gehören zu dieser Klassenlinie. Keine Klassenmigration dadurch beauftragt. Danach komplexere Effekte. Niagara/Materialien zuerst verwenden; eigens modellierte Meshes bei Bedarf ergänzen. Keine unabhängige Welt-/Monster-/Itembaustelle anfangen. Ruhigere, eigens abgestimmte Kurzanimationen sind weiterhin offen; vorhandene akzeptierte Animationsassets erhalten. Testszene: Trainingsziel 2 mit bestätigtem Zwei-Meter-Rückzug, besiegbare Testkreatur 3 und Lager.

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

Anschließender Nutzerauftrag vom 31. Oktober: Nahkampf-Autoattacks für Butcher, Abenteurer, Schamane, Druide, Ritter, Gladiator und Schurke implementiert, gebaut, elf native Testgruppen bestanden und mit Sicherung installiert. Gladiator/Schurke: zwei getrennte Kontakte mit 100/90 Prozent Schaden, gleichmäßig um einen halben Grundzyklus versetzt; andere Klassen ein Kontakt. Aktuelle physische Tempostat-Kurve, gemeinsame Treffer-/Block-/Crit-/Rüstungskette und Abbruchprüfung pro Hand. Waffenanimationen separat offen; Seelenjäger-Armbrust nicht durch diesen Nahkampfpfad umgesetzt. Details: [Nahkampf Autoattacks](docs/melee-auto-attacks.md). Danach gilt weiter die vereinbarte Reihenfolge Werteklärung → Passive.

Vollständige Bestandsaufnahme vom 31. Oktober 2026: [Skills und begonnene Spielsysteme](docs/skill-system-audit.md), einschließlich Ausführung, Charakterwerten, Animationen/VFX, offenen Regelentscheidungen, Klassenübersicht und allen 245 zugewiesenen Skilldefinitionen. Reproduzierbare Auszählung: `node scripts/auditSkillSystem.js`; Ergebnis `data/reports/skill-system-audit.json`. Der Bericht trennt Katalogdefinition, vorhandenen Laufzeitpfad und tatsächliche Abnahme.

Verbindliches anschließendes Nutzerfeedback: Zuerst offene Werte/Regeln klären, danach unvollständige Passive einschließlich Zusatzmechaniken der bereits stattragenden Passiven. Anschließend übrige Einzeltreffer samt mechanischen Wirkungen wie Festhalten, Abwehrsenkung und Lebensraub schließen. Flächen/Mehrfachangriffe erst spät nach den anderen einschlägigen Mechaniken, aber vor Abschluss aller Animationen möglich. Vollständige Sonderressourcen ebenfalls spät; vor oder nach Flächen noch offen. Gruppenwirkungen beim Bereich Soziale Funktionen/Gruppen umsetzen, Begleiter-/Beschwörungs-/Tamingwirkungen beim Begleitersystem. Vorbereitete Definitionen/Berechnungen nicht als fertige Spielausführung ausgeben. Bewegungsfähigkeiten wegen geplanter Änderungen nur vormerken. Alle 16 Reserve-Skills einschließlich Bildern aus der aktuellen Abarbeitung herausnehmen und erhalten; Löschentscheidung später separat. Keine neue unabhängige Baustelle durch diese Neuordnung beginnen.

| Thema | Nächster offener Abgleich | Grundlage |
| --- | --- | --- |
| Spielbeitritt, Speicherung und Wiederherstellung | Aktueller Entwicklungsumfang in Version; bei späterer Serverabnahme Mehrclient-/Ausfall-/Wiederanlauffälle, vollständigen Clientneustart im Todesstatus und paketierte Builds gezielt prüfen. | [Frontend-Stand](docs/frontend-level.md), [Backend-Anbindung](docs/unreal-backend-connection.md) |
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
