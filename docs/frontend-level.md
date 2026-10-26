# Frontend-Level und lokaler Entwicklungsstart

Stand: 25. Oktober 2026.

## Live Coding: aktueller lokaler Befund

Live Coding ist im Editor aktiviert, aber noch nicht zuverlässig nutzbar. Der erste Patch am 25. Oktober scheiterte beim Zusammensetzen mit der aus `FrontendApiHost` kopierten Plugin-DLL (`Cannot find contributions`, `.voltbl`); der Clienteditor stürzte ab. Ein anschließend direkt im installierten Projekt gebautes Plugin kompilierte erfolgreich, wurde jedoch von Windows Code Integrity blockiert (Ereignisse 3033/3077, Fehler 0xc0e90002). Die Sicherheitseinstellungen wurden nicht verändert. Die Modulzuordnung wurde auf die zuvor funktionierende DLL zurückgestellt; der Dedicated Server blieb aktiv. Bis eine passende, von Windows akzeptierte Build-Grundlage vorhanden ist, keine weiteren Live-Coding-Patches gegen die kopierte Host-DLL versuchen.

Auf Wunsch des Nutzers bleiben wir vorerst bei normalen Builds mit anschließendem Neustart; keine weiteren Live-Coding-Versuche einplanen. Kleine UI-Änderungen bündeln und gemeinsam prüfen. Der bisherige Build über `unreal/BuildFrontendApi.ps1` funktionierte anschließend wieder (rund acht Sekunden inkrementell). Die angeheftete XP-Anzeige sitzt zwischen den Zusatzleisten über F6. Daueranzeige und Hover zeigen nur noch die Prozentzahl mit zwei Nachkommastellen, ohne absolute XP-Werte. Client und lokaler Dedicated müssen vor dem Austausch ihrer gemeinsam geladenen Plugin-DLL geschlossen sein; den Charakter vorher regulär speichern und abmelden.

## Grundlage der Skill-Seite

`UCelestSkillsWidget` ist eine nahezu bildschirmfüllende Seite (K und gemeinsames Schließen-X). Links liegt eine größere, in zwei Richtungen durch Ziehen des freien Hintergrunds verschiebbare Fläche ohne Tabs und Scrollbalken. `UCelestSkillCanvas` begrenzt die Bewegung so, dass der Baum erreichbar bleibt. Der Rassenskill steht oben; die Anordnung folgt den echten Lernleveln, mit mehreren nebeneinanderliegenden Knoten pro Level. Nur bestätigte Lernvoraussetzungen erhalten Verbindungslinien; spätere thematische Gruppen werden damit nicht ungeprüft zu Lernpflichten. Rechts stehen Typ, Lernrang, Beschreibung und ein eigener Voraussetzungenbereich mit Charakterlevel und SP für die nächste Stufe.

`UCelestSkillNodeWidget` enthält die gemischten Platzhalterbilder aus `unreal/UI/Icons/Skills`, einen pulsierenden Unreal-UI-Materialrahmen, den Rang klein im Icon und ein eigenes Namenskästchen über den Verbindungslinien. Die Bilder klassifizieren keine Schadensart. `/Game/UI/Materials/M_UI_SkillGlow` und die Texturen werden durch `unreal/ImportSkillVisuals.py` erzeugt; externe Packs sind nicht nötig. Nach bestätigtem Speichern des Lernens läuft ein Goldimpuls über die eingehende Verbindung und einmal um den Iconrahmen. Dafür läuft nur vorübergehend ein aktiver Slate-Timer.

Der Dedicated Server prüft Skillnummer, erwarteten bisherigen Rang (Schutz vor doppelten Klicks), Charakterlevel, bekannte Kosten, Ranglimit und verfügbares SP-Guthaben. Danach werden SP und `learnedSkills` im selben sequenzierten, wiederholbaren Speicherauftrag gesichert. Geteilte Skillvorlagen `currentSkillLv` sind niemals Charakter-Lernstände. Bestehende Charaktere beginnen mit leerem persönlichem Lernstand. Der Rassenskill ist ab Level 1 bis zu seinem bisherigen Maximalrang ohne weitere Charakterlevel-Schranken lernbar. Nach der globalen Lernregel sind nach dem ersten Freischalten alle Ränge bis zum jeweiligen Klassenmaximum verfügbar, sofern ihre Kosten bekannt sind und die Voraussetzungen erfüllt sind. Es gibt keine zusätzliche pauschale Charakterlevel-Sperre je Rang. Es werden keine neuen Skill-, Item- oder Titelbedingungen erfunden. Ausführung und passive Stat-Effekte sind noch nicht an diesen Lernstand angeschlossen; die Belegung der beiden Hauptreihen ist inzwischen angebunden.

Die gemeinsamen Startabhängigkeiten liegen in `services/skillTree.js` und gelten für alle Klassen mit den jeweiligen Fähigkeiten: Rassenskill Rang 2 öffnet Waffen-/Ausdauertraining und Bindung/Kontrolle/Zucht. Die drei Pet-Grundlagen sind in Datenbank, lokalem Katalog und Lernlevelplan auf Charakterlevel 3 gesetzt (Sicherung unter `data/balancing/history/before-pet-level-three-1792962230162`). Bindung öffnet Tamen; Kontrolle öffnet Beschwören; Beschwören öffnet Zurückrufen, seitlich auf derselben Lernlevel-Zeile. Zucht hat keinen Nachfolger. Ausdauertraining öffnet Rüstungstraining, Ausweichrolle und Doppelsprung. Erweiterung der Sinne/des Geistes benötigt Rüstungstraining und Waffentraining nach der globalen Vorgängerregel; Ausweichtraining benötigt Ausdauertraining. Wo kein anderer Rang ausdrücklich vereinbart wurde, gilt Vorgängerrang 3, begrenzt durch den Maximalrang dieser Klasse. Der erste Klassenangriff bleibt an Waffentraining Rang 2 gebunden.

Waffen- und Rüstungszweig sind links vom Bewegungszweig angeordnet. Ausdauertraining hat einen gemeinsamen Stamm mit Abzweig zur Rüstung und einem separaten Verzweigungspunkt vor Ausweichrolle/Doppelsprung. Ausweichtraining setzt denselben Stamm nach unten fort. Die Verbindung vom Waffentraining zur Erweiterung der Sinne/des Geistes läuft zwischen Feuerpfeil und Rüstungstraining; die Rüstungsvoraussetzung trifft sie am gemeinsamen Knoten. Die 3600 Pixel breite Fläche reserviert links und rechts zusätzlichen Platz, ohne die bisherigen Starter-Abstände zu vergrößern. Native Geometrieprüfungen sichern ab, dass die Starterverbindungen keine unbeteiligten Skill-Kästchen durchlaufen und die beiden Bewegungsfähigkeiten denselben Stamm nutzen.

Die Pet-Linie hat einen gemeinsamen Stamm mit Verzweigungspunkt vor den drei Grundlagen. Verbindungslinien folgen den tatsächlichen Voraussetzungen; übersprungene Zeilen werden auf Hindernisse geprüft. Die Namen werden ausschließlich in der rechten Beschreibung und im Tooltip angezeigt. `CelestSkillTree::Arrange` und `Connect` halten Layout und Verdrahtung zusammen.

Die API enthüllt zunächst nur die Skills bis Lernlevel 10. `completedSkillQuests` enthält ausschließlich serverseitige Abschlussmarker: `foundation` plus Charakterlevel 10 enthüllt bis 40, `specialization` plus Charakterlevel 40 zusätzlich die 42er-Skills; spätere Skills erscheinen bei ihrem Lernlevel. Gelernte ältere Skills bleiben sichtbar. Keine Spieler- oder Speicherroute akzeptiert diese Questmarker als freie Eingabe. Die konkreten Quests und ihr Abschlussereignis sind noch nicht implementiert; ohne diese Ereignisse bleiben höhere Etappen absichtlich verborgen. Der vollständige Katalog kann nur intern für Prüfungen angefordert werden. Persönliche Ränge werden unabhängig vom sichtbaren Katalog gesichert, damit eine Enthüllungsgrenze keine Lernstände löscht.

Automatische Regressionen verwenden die echten Lernlevel-Verteilungen von Hunter, Ritualist und Druide: gleiche Level in einer Zeile, aufsteigende Level nach unten und keine überlappenden Knoten. Die serverseitigen Enthüllungsregeln werden für dieselben drei Klassen und einen späteren Überraschungsskill auf Level 123 geprüft. Die spätere Klassenverdrahtung bleibt Gegenstand der gemeinsamen Durchsicht.

Die lokalen Testboxen (`-CelestInventoryTestPickups`) bestehen aus sieben goldfarben mit X beschrifteten Boxen für je 500 SP und vierzehn türkis mit Y beschrifteten Boxen für je 350.000 XP. X und Y stehen in zwei kompakten Lagern mit ungefähr zwei Metern Abstand zwischen den nächsten Boxen. Die XP-Kurve kommt aus der Datenbank und wird dem Dedicated im Statprofil mitgegeben. XP-Zuwachs überträgt Reste, unterstützt mehrere Levelaufstiege pro Vergabe und berechnet Levelwerte und nächsten XP-Bedarf neu. Unbekannte Schwellen, ungültige Werte und Überläufe werden ohne Änderung verworfen; Skillpunkte pro Level werden nicht erfunden. 414 XP führen von Level 1 nach Level 10. Anspruch, Reichweite und Sichtlinie bleiben serverseitig geprüft; Inventar und F-Belegungen bleiben erhalten. Lernstände, Level und XP werden gemeinsam gesichert.

`/Game/Frontend/L_Frontend` ist ein leeres lokales Menü-Level. Sein World-Settings-Override ist `CelestFrontendGameMode`: kein Default-Pawn, kein Spectator-Pawn, kein automatischer Spielspawn. Login, Charakterauswahl und Erstellung bleiben Widgets. Für spätere Hintergründe oder Vorschaufiguren kann dieses Level erweitert werden; es enthält keine Kopie der Spielwelt.

Unter Projekteinstellungen → Projekt → Maps & Modes sind Editor Startup Map und Game Default Map auf `L_Frontend` gesetzt. Server Default Map bleibt `/Game/ThirdPerson/Lvl_ThirdPerson`. `FrontendMap` in den Celest-Frontend-Einstellungen zeigt ebenfalls auf `L_Frontend`, damit Rückkehr und Fehlerbehandlung dort landen. Beide Maps stehen in MapsToCook. Der Map-Generator `unreal/BuildFrontendLevel.py` legt die Menü-Map im Buildhost an und überschreibt keine bereits gestaltete Map mit einer neuen leeren Welt.

Die Auswahl zeigt echte Accountcharaktere als nebeneinanderstehende Karten mit Name, Level, Klasse und Rasse. Die leere Vorschaufläche ist für spätere Modelle reserviert. Markierung und „Welt betreten“ bleiben getrennt. Erstellen, Aktualisieren, Abmelden und zweistufiges Löschen mit Abbrechen sind erhalten. Eine leere Liste erlaubt weiterhin Erstellung; Accountlimit und laufende Anfragen sperren die passenden Aktionen.

„Welt betreten“ holt unverändert ein kurzlebiges Ticket vom Backend. Der Client reist zum Dedicated Server, der Ticket und Charakterdaten prüft und erst danach den Pawn erzeugt. Kontoanmeldung bleibt im GameInstance-Subsystem beim Mapwechsel erhalten. Normales Verlassen speichert und kehrt zur Menü-Map zurück.

## Teststarter

Der normale Editor-/Spielstart aktiviert keine automatische Anmeldung. Für gezielte lokale Tests gibt es `unreal/StartDevelopment.ps1`, zusätzlich im Unreal-Projekt unter `Development/` installiert. Vorher den Projekteditor schließen; ein bereits laufender Dedicated Server darf geöffnet bleiben.

```powershell
# Nur Login starten, keine Zugangsdaten lesen
.\Development\StartDevelopment.ps1 -Mode Login

# Testaccount anmelden und bei der Auswahl stehen bleiben
.\Development\StartDevelopment.ps1 -Mode Selection

# Vorhandenen Testcharakter wählen und regulär dem Dedicated beitreten
.\Development\StartDevelopment.ps1 -Mode Play -CharacterName 'Skilltestad3082'
```

Der Starter öffnet den Editor und beginnt PIE. `Selection` und `Play` lesen ausschließlich die lokale, ignorierte Datei `Saved/Local/TestAccount.json` mit den Feldern `username` und `password`; `-AccountFile` kann eine andere lokale Testdatei angeben. Ohne `-CharacterName` nutzt Play den ersten eigenen Charakter. Kein Charakter wird automatisch erstellt. Die Datei wird nicht mit Git gespeichert. Zugangsdaten erscheinen nicht in Argumenten, Reise-URLs oder Meldungen.

`Play` benötigt Backend und Dedicated Server. Die Anmeldung, Charakterliste und Beitrittsprüfung laufen über den normalen Spielablauf. Der Editor-Python-Treiber gilt nur für den ausdrücklich so gestarteten Prozess und ist kein Shipping-Login oder Server-Bypass. Nach normalem Neustart erscheint wieder der Login.

## Prüfung

C++-Build und zehn native Frontendtests mit 18 isolierten HTTP-Anfragen. Neue Prüfungen: Menü ohne Default-/Spectator-Pawn, leere Liste, Accountlimit, korrektes Weiterreichen der Charakter-ID, getrennte Auswahl und Beitritt sowie gesperrter Beitritt bei veralteter Auswahl oder laufender Anfrage. Reale Sichtprüfung: Login auf L_Frontend ohne Spielfigur; automatische Testanmeldung bis zur neuen Kartenansicht; Weltbeitritt zum separaten lokalen Dedicated mit HP/Mana-Anzeige; Speichern und Rückkehr zur Auswahl auf L_Frontend. Dabei wurde nur der bestehende Testcharakter verwendet, kein neuer erstellt oder gelöscht.

Auch der komplette direkte Entwicklungsstart mit `-Mode Play -CharacterName Skilltestad3082` wurde im installierten Projekt ausgeführt: normale Testanmeldung, eigener Charakter gewählt, Ticket angefordert, zum separaten Dedicated gereist und dort bestätigt gespawnt. Der Treiber meldete „gameplay ready“ und entfernte seinen Tick-Callback.

Der strukturelle Abgleich der bestehenden Voraussetzungen umfasst alle 13 Klassen (Bericht `tmp/all-class-tree-audit.json`): keine fehlenden Vorgänger und keine Zyklen. Das bestätigt die bestehenden Startregeln, nicht die fachliche Vollständigkeit späterer Angriffszweige. Beim Kräuterkundler sind 17, beim Luminet ein Lernlevel noch offen. Ritter beginnt laut bestätigtem Plan auf Level 10; Abenteurer und Schamane haben darin noch keinen ersten Angriff festgelegt. Seelenspeicher, Erzeugung und Verbrauch müssen im Klassenreview getrennt als Lernabhängigkeiten oder Laufzeitbedingungen erfasst werden; der augenblickliche Seelenvorrat ist keine permanente Lernvoraussetzung.

Feuerpfeil (#51) ist nach der globalen Lernregel bis zum Klassenmaximum ausbaubar und behält seine ausdrücklich bestätigte Ausnahme Waffentraining Rang 2. Die bestehenden SP-Kosten je Rang und das erste Charakterlevel 6 bleiben erhalten. Eine zusätzliche Rang-6-Sperre besteht nicht mehr. Die 350.000 XP gelten ausschließlich für die markierten lokalen Test-Pickups, nicht für normale Spielbelohnungen.

## Jäger: geprüfte Fortsetzung bis Level 40

Nur für `hunter`: Waffentraining → Bogenschießtraining als eigener äußerer linker Strang. Hauptpfad: Feuerpfeil → Kettenschuss → Gebundener Schuss → Schockschuss → Entzugspfeil → Voll Durchziehen. Treffsicherheit zweigt rechts von Gebundener Schuss ab, Giftpfeil rechts von Entzugspfeil. Voll Durchziehen öffnet Verstärkter Pfeil sowie Auge des Falken; Auge des Falken → Auf der Jagd → Macht des Begleiters fächert nach rechts auf. Für Verstärkter Pfeil wurde von den genannten Alternativen vorläufig Voll Durchziehen gewählt. Alle Verbindungen verwenden inzwischen die globale Vorgängerregel (Stufe 3 oder niedrigeres Klassenmaximum); Charakterlevel und Kosten bleiben aus dem bestehenden Katalog. Andere Klassen erhalten diese Jäger-Zuordnungen nicht. Beim Testcharakter Skilltestad3082 ist `foundation` und `specialization` zum Testen als abgeschlossen markiert.

## Kompakte Zeilen

Die vertikalen Zeilenabstände betragen auf Wunsch 120 statt 190 UI-Einheiten (rund 37 Prozent kürzer zwischen erster und letzter Zeile). Icongröße und Schrift bleiben erhalten; das Namenskästchen liegt bei Y 92 mit 24 Einheiten Höhe, der Knotenslot ist 120 hoch. Ausgangspunkte und Verzweigungen sind an die kürzeren Abstände angepasst. Die Pet-Dreifach-Verzweigung liegt 24 Einheiten über ihrer Zielzeile, damit die äußeren Linien nicht durch Kontrolle laufen. Elf native Tests einschließlich Knoten- und Starter-Liniengeometrie bestehen.

## Fähigkeiten-Arbeitsfläche mit Hotbar-Aussparung

Das Fähigkeitenfenster füllt den Viewport mit geraden Außenkanten. Oben stehen Fähigkeiten (18), Level und Skillpunkte (14) sowie das mittig ausgerichtete Schließen-X. Kontextzeile, Ziehhinweis und Namensschilder an den Icons entfallen; die Skillbeschreibung verwendet Titel 16 und Text 14. Die rechte Spalte erhält ungefähr 300 UI-Einheiten weniger Breite als zuvor (mit Mindestbreite für schmale Viewports).

Unter dem Rassen-Icon steht ein 100 Einheiten langer gemeinsamer Stamm; danach laufen die Levelzeilen mit 120 Einheiten Abstand weiter. Mausrad: 100, 90, 80 Prozent, keine weiteren Zoomstufen. Der Punkt unter dem Mauszeiger bleibt beim Zoomen möglichst erhalten; Panning und Grenzen verwenden die skalierten Ausmaße.

Unten in der Mitte bleibt eine echte Lücke von 710 × 244 UI-Einheiten für beide Hauptreihen, Zusatzleisten, Steuerelemente und XP der bestehenden Hotbar. Drei geclippte Ansichten teilen sich denselben Pan-/Zoomzustand, damit der Baum auch neben der Aussparung bis unten weitergezeichnet und bedient wird. Die Hotbar wird nicht global im Z-Index angehoben. Die Verschiebegrenzen erlauben es, jeden unteren Skill oberhalb der Aussparung zu erreichen.

Doppelklick auf ein Skill-Icon ruft dieselbe Lernprüfung und denselben serverseitigen Speichervorgang wie der Lernbutton auf. Ein einfacher Klick wählt weiterhin nur aus. Gelernte nicht-passive Skills lassen sich aus dem Baum oder einer belegten Hauptleiste auf Zahlen- und F-Reihe ziehen. `toolbarSkills` speichert separate, eindeutige Referenzen auf gelernte Skillnummern (bar 0=F-Reihe, bar 1=Zahlenreihe). Schloss, Lernstand, passiver Typ, Reihe und Index werden autoritativ geprüft. Eine neue Belegung ersetzt die vorherige Referenz; verschobene Skills werden nicht dupliziert. Auf F-Plätzen wird eine vorhandene Item-Verknüpfung entfernt, das Item bleibt im Inventar. Items bleiben auf der Zahlenreihe verboten. Skillausführung folgt separat; die Belegung der Zusatzleisten ist unten beschrieben. Neue Backend- und native Tests decken Persistenz, ungültige Belegungen, Lock und Zoomgrenzen ab.

Das Ersatzbild für Skills unter dem benötigten Charakterlevel wurde noch nicht geliefert; bis dahin bleibt die bisherige abgedunkelte Darstellung. Alle 14 Y-Testboxen vergeben 350.000 XP, der Interaktionshinweis zeigt denselben Wert. Die neuen Texte sind UTF-8, damit Umlaute korrekt erscheinen.

## Rechtwinklige Verbindungen und globale Vorgängerregel

Die bestätigten Verbindungen verlassen die Icons entlang gerader horizontaler/vertikaler Segmente. Der Rassenstamm verzweigt rechtwinklig zum Waffentraining. Ausweichrolle und Doppelsprung treffen auf eine gemeinsame horizontale Querlinie am Ausdauerstamm, ohne dadurch voneinander abhängig zu werden. Gebundener Schuss → Treffsicherheit sowie Entzugspfeil → Giftpfeil/Voll Durchziehen verlaufen seitlich hinaus und anschließend gerade hinunter. Beim Jäger stehen Voll Durchziehen, Auge des Falken, Auf der Jagd und Macht des Begleiters in einer rechten Spalte; Verstärkter Pfeil bleibt auf gleicher letzter Lernlevel-Zeile links daneben. Giftpfeil endet weiter rechts.

`starterTreeMetadata` bestimmt auf bestehenden bestätigten Kanten die erforderliche Vorgängerstufe als min(3, tatsächliches Klassenmaximum des Vorgängers). Explizite Ausnahmen bleiben: Rassenskill 2 für die Grundlagen sowie Waffentraining 2 für den ersten Level-6-Angriff. Alle persönlichen Ränge bleiben erhalten; es erfolgt keine automatische Höherstufung. Die Anforderung wird auch beim weiteren Lernen geprüft: Wenn ein früher gelernter Nachfolger nur einen Vorgänger auf Stufe 1 hat, muss dieser zunächst nachgezogen werden. Die Meldung über offene weitere Lernlevel entfällt für die durch diese globale Regel freigegebenen Ränge. Die bisherigen Charakterlevel, SP-Kosten, Maximalränge und Quest-Enthüllungen bleiben gültig; unbekannte Kosten werden weiterhin nicht erfunden. Weitere klassenspezifische Kanten werden erst bei ihrer Durchsicht festgelegt. 26 Backend- und elf native Tests prüfen die Regel sowie die vollständige bestätigte Jäger-Geometrie auf rechtwinklige Segmente und Knotenüberschneidungen.

Für den aktuellen Testcharakter Skilltestad3082 ist auch die Level-40-Quest (`specialization`) als abgeschlossen gesetzt. Dadurch sind die 42er-Skills sichtbar; spätere Skills erscheinen weiterhin erst bei ihrem jeweiligen Lernlevel. Andere Charaktere erhalten diese Freigabe nicht automatisch. Die 14 Y-Testboxen vergeben nun je 350.000 XP.

## Zusatzleisten und Entfernen von Belegungen

Alle Y-Testboxen vergeben 350.000 XP. Kontrolle benötigt weiterhin Adaption 2; Bindung und Zucht benötigen nun Kontrolle 1. Besondere Begleiter (#226 Seelenbegleiter, #244 Naturgeist und der vorhandene passive Ritualistenknoten #237 Morrak’s Meister) liegen links neben Bindung und sind damit verbunden. Bestehende Level-/Questfreigaben bleiben erhalten; Bindung benötigt nach der globalen Regel Stufe 3 oder sein niedrigeres Klassenmaximum. Ein eigener aktiver Dämon-Beschwörungsskill fehlt weiterhin im Katalog.

Die linke Zusatzleiste nimmt Tamen, Beschwören und Zurückrufen an; ihr fünftes Feld nimmt Seelenbegleiter/Naturgeist an. Die rechte Viererleiste nimmt gewöhnliche aktive Skills und Buffs an. Alle Belegungen werden unter toolbarSkills gespeichert (bar 2 links, bar 3 rechts); passive Skills bleiben ausgeschlossen.

Bei offenem Schloss entfernt Herausziehen auf freie Weltfläche oder leeren Baumhintergrund ausschließlich die Hotbar-Verknüpfung. Inventarinhalt und erlernte Ränge bleiben bestehen. Ein ungeeigneter Slot, Escape oder abgebrochener Drag erhält die Quelle. Der Server prüft Schloss und ursprüngliche Referenz erneut, damit ein veralteter Drag keine inzwischen ersetzte Belegung entfernt. 27 gezielte Backendtests und elf native Tests bestehen.

## Korrektur: Dock-Hit-Testing und Enthüllung bei Levelaufstieg

RefreshDockMode ließ die sichtbaren Zusatzleisten bisher auf HitTestInvisible stehen und sperrte dadurch auch ihre Slot-Kinder. Sichtbare Docks verwenden jetzt SelfHitTestInvisible, damit die vorhandenen Dropziele erreichbar bleiben. Native Regressionstests prüfen beide Seiten nach Moduswechsel.

Der authentifizierte Dedicated erhält zukünftige Skilldefinitionen samt vom Backend berechnetem discoveryLevel; nur freigegebene Einträge werden an den Client repliziert. Bei XP-Zuwachs werden erreichte Einträge sofort einmalig in die sichtbare Liste übernommen, bestehende Ränge bleiben erhalten. Fehlende Questfreigaben bleiben gesperrt. Native Tests prüfen die Enthüllung auf 47 und 49 ohne erneuten Login sowie den Erhalt gelernter Ränge und Questgrenzen. Im tatsächlichen Jäger-Katalog gibt es aktuell keinen Level-47-Skill: nach Seelenbegleiter 42 folgt Präzisionsschuss 55, danach Waldläufer/Pfeil der Vorfahren 60 und Salve 65. Die Lernlevel wurden nicht geändert.

Alle 14 Y-Testboxen geben jetzt 350.000 XP. 28 Backendtests und elf native Tests bestehen.

## Jäger: bestätigte Voraussetzungen nach Level 42

Präzisionsschuss (#86, Level 55) benötigt Treffsicherheit (#153) 10. Waldläufer (#156, Level 60) benötigt Auf der Jagd (#10) 5. Pfeil der Vorfahren (#157, Level 60) benötigt Waldläufer 1 und steht auf derselben Ebene rechts daneben. Salve (#88, Level 65) benötigt gleichzeitig Verstärkter Pfeil (#121) 20 und Bogenschießtraining (#18) 10. Diese ausdrücklich bestätigten Ränge ersetzen hier die globale Vorgängerregel; sie gelten auch beim Ausbau. Die tatsächlichen Maximalstufen wurden am Live-Katalog geprüft. Andere Klassen und bestehende persönliche Ränge bleiben erhalten.

Präzisionsschuss wird um den Giftpfeil-Strang herum verbunden; Waldläufer fächert rechts von Auf der Jagd auf. Bogenschießtraining erreicht Salve über eine äußere linke Linie, ohne durch die Angriffsknoten zu laufen. Native Geometrieprüfungen prüfen alle neuen Kanten auf rechtwinklige Segmente und Knotenüberschneidungen. 29 Backendtests und elf native Tests bestehen. Die Y-Testbelohnung beträgt nun 350.000 XP je Box; X bleibt 500 Skillpunkte.

## Y-Reserve für mehrere Charaktertests

Zusätzlich zu den bisherigen 14 Y- und sieben X-Boxen entstehen 56 weitere Y-Boxen in einem separaten Lager (acht Spalten, sieben Reihen). Gesamt: 70 Y-Boxen zu je 350.000 XP. Das neue Lager liegt nach Korrektur an festen, anhand der Map-Geometrie geprüften Koordinaten innerhalb der Arena: X -1300 bis -705, Y 600 bis 1140. Alle 56 Positionen liegen mit mindestens 40 Einheiten Abstand außerhalb der Hindernis-Bounds. Die Bodenprüfung verwirft fehlenden Boden, steile Treffer und beim Reservelager Treffer außerhalb der Bodenhöhe 0; es gibt keinen schwebenden Fallback mehr. Alle Boxen gehören zur laufenden Dedicated-Welt und werden beim Charakterwechsel nicht neu erstellt. Kein Respawn wurde ergänzt. Der normale Spielstart ohne CelestInventoryTestPickups bleibt unverändert. C++-Build erfolgreich.

## Erster Klassendurchgang: gemeinsame Grundlagen

Die vorhandenen Testcharaktere Skilltestad3082, abt, glad, Herbi, Drudi und Heili haben beide Test-Questmarker foundation/specialization. Keine globale Questumgehung und keine automatische Freigabe neuer Accounts. Die gezielte Datenänderung ist unter tmp/before-first-six-foundations.json gesichert.

Abenteurer erhält vorerst zusätzlich Adaption (#5) durch die bisher fehlenden Klassennamen-Zuordnungen. Kreuzhieb (#248) hat für adventurer den Lernlevel-Override 6; die Klassenvariante verwendet dadurch wie die anderen ersten Angriffe Waffentraining 2. Erweiterung des Körpers (#45) verwendet außerhalb des Gladiators das gemeinsame Schema Rüstung/Waffentraining. Erste Hilfe bleibt bis zur ausdrücklichen Zuordnung ein offener Sonderfall.

Rüstungstraining steht generell seitlich auf gleicher Höhe wie Ausdauertraining, während sein Lernlevel 4 erhalten bleibt. Beim Gladiator benötigt Erweiterung des Körpers ausschließlich Rüstungstraining. Mächtiger Hieb (#77) folgt Holzspalter (#61): erster Rang benötigt Holzspalter 1, Ausbau ab zweitem Rang Holzspalter 3. Der Transportwert furtherPrerequisiteLevel wird beim Dedicated-Lernen und in der Beschreibung rangabhängig ausgewertet. Druide/Heiler: Eisranken (#30) folgt Energieschlag (#36), Vorgängerrang 3. Die zweiten Angriffe stehen jeweils unter dem ersten im Angriffspfad.

34 Backendtests und elf native Tests bestehen, darunter gemeinsame Grundlagen für die sechs Klassen, Gladiator-Rangwechsel und seitliche Rüstungsanordnung. Ritter/Knife→Knight bleibt ausdrücklich für den späteren Abgleich zurückgestellt. Kräuterkundler hat im vorhandenen Katalog teils noch offene Lernlevel; hierfür wurde kein Level erfunden.

## Zweiter Durchgang, vorbereitet ohne Neustart

Abenteurer: Lebenstransfer ← Beschwören 1; Breitschwert-Training ← Waffentraining; Blutender Schnitt ← Kreuzhieb; Beharrlichkeit, Verstärkung des Körpers und Durchhalten ← Erweiterung des Körpers; Körperbeherrschung ← Durchhalten; Rudelangriff ← Blutender Schnitt; Wirbelnde Klinge ← Rudelangriff; Erste Hilfe ← Ausdauertraining; Macht des Begleiters und Wilde Bindung ← Bindung; Scharfer Instinkt ← Erweckung der Leidenschaft. Außer der expliziten Beschwören-1-Voraussetzung gilt Rang 3 oder niedrigeres Klassenmaximum. Breitschwerttraining/Sprungschlag stehen links, Körper-Zweige mittig, Erste Hilfe rechts vom Ausdauerzweig, zusätzliche Bindungszweige außen rechts. Sprungschlags Vorgänger beim Abenteurer, Macht der Wildnis und Erweckung der Leidenschaft bleiben offen. Die erwähnte „Ermächtigte Wildnis“ ist unter diesem Namen im aktuellen Abenteurerkatalog nicht als eigener Eintrag vorhanden.

Gladiator: Provozieren ← Ausdauertraining; Dual Axttraining ← Waffentraining; Schmetterschlag ← Mächtiger Hieb; Standhaft, Sprungschlag und Verstärkung des Körpers ← Erweiterung des Körpers. Weitere Wut-/Buff-Zweige bleiben bis zum nächsten Review unverändert.

Änderungen sind für den gemeinsamen nächsten Neustart vorbereitet; laufende Client-/Dedicated-Prozesse werden auf ausdrücklichen Wunsch nicht unterbrochen.

Die vorbereiteten Abenteurer-/Gladiator-Zweige wurden nach ausdrücklicher Neustartfreigabe übernommen. Build, 35 Backendtests und elf native Tests bestanden; aktive Spielsitzungen vor dem Dedicated-Neustart regulär gespeichert.

## Abenteurer und Gladiator: abschließende Kantenkorrekturen, noch nicht übernommen

Abenteurer: Sprungschlag ← Blutender Schnitt; Rudelangriff bleibt ← Blutender Schnitt und rückt weiter links; Wirbelnde Klinge ← Sprungschlag; Dash ← Sprungschlag. Dash steht grafisch eine Ebene unter Sprungschlag, behält aber seinen bisherigen Mindestlevel 8 und kann durch die neue Voraussetzung erst nach Sprungschlag gelernt werden. Bufffolge: Verstärkung des Körpers → Macht der Wildnis → Erweckung der Leidenschaft → Scharfer Instinkt. Damit haben alle Nicht-Rassenskills einen Vorgänger.

Gladiator: Energieausbruch und Durchhalten ← Verstärkung des Körpers; Sprungschlag ← Schmetterschlag (ersetzt Erweiterung des Körpers); Innere Kraft ← Dual Axttraining; Energie der Wut ← Waffentraining. Wutklinge, Sturm der Wut, Wutexplosion und Ausbruch der Wut benötigen jeweils Energie der Wut. Überlebenswille ← Durchhalten; Kriegerischer Ansturm ← Sprungschlag; Volles Potential ← Wutexplosion; Glück des Narrens ← Volles Potential; Blutiger Durchbruch ← Kriegerischer Ansturm. Übrige bestätigte Kanten bleiben erhalten.

Wut-Zweige stehen links vom Dual-Axttraining. Wutexplosions Verbindung umgeht die gleichstufige Wutklinge, damit keine falsche Abhängigkeit entsteht. Rüstungstraining verbindet Erweiterung des Körpers direkt am seitlichen Iconrand, ohne den bisherigen kurzen Merge-Stummel. 35 Backendtests prüfen unter anderem alle Nicht-Rassenskills auf Vorgänger, Referenzen und Zyklen. Auf ausdrücklichen Wunsch kein Neustart und keine Übernahme ins laufende Spiel vor der nächsten Freigabe.

## Druiden-Durchgang und Session-Rückkehr, noch nicht übernommen

Druide: Eislanze ← Eisranken; Zweihändiges Streitkolbentraining ← Waffentraining; Windfesseln ← Eislanze; Macht des Wassers und Macht des Geistes ← Erweiterung des Geistes; Windschlitzer ← Windfesseln; Manaexplosion und Vakuumimpuls ← Windschlitzer; Adrenalin ← Ausdauertraining; Bannmagie ← Erweiterung des Geistes; Gunst der Sylphen ← Naturgeist; Herr der Elemente ← Ätherregen; Himmelsbrecher und Kanalisierung ← Herr der Elemente; Katalysator Rein ← Ätherregen; Vergessener Zauber ← Katalysator Rein; Dornige Rose ← Eisranken. Ätherregen ← Adrenalin ist auf Wunsch vorläufig gesetzt und kann nach dem gemeinsamen Abgleich geändert werden. Ränge folgen der Vorgängerregel, mit dem vorhandenen Klassenmaximum begrenzt.

Kräuterkundler-Diagnose am Live-Katalog: alle 32 Skills vorhanden, 17 ohne definiertes Mindestlevel. Deshalb sind nach Level 10 nur Eislanze 12, Aura Unterdrückung 22 und Windschlitzer 22 sichtbar. Auch auf 65 werden unbekannte Lernlevel nicht geraten. Keine Daten- oder Leveländerung am Kräuterkundler.

Session: Access-Token 900 Sekunden, Refresh-Token sieben Tage. Die Rückkehr zur Auswahl und das initiale Laden des Menüs prüften vorher nur IsAuthenticated und ignorierten einen noch gültigen Refresh-Token. Beide Stellen verwenden nun CanResumeSession; das bestehende Run-Verfahren erneuert das Zugriffstoken vor der Charakteranfrage. Logout bleibt endgültig. Der synthetische HTTP-Test lässt den Zugriffstoken vor dem vorhandenen Refresh-Schritt explizit ablaufen und prüft Wiederaufnahme sowie Logout. Kein zusätzlicher Live-Login und keine Änderung der Token-Laufzeiten.

Die Runde besteht aus Jäger, Abenteurer, Gladiator, Kräuterkundler, Druide und Heiler; nur Heiler-Review steht noch aus. Kein Spiel-Neustart vor ausdrücklicher Freigabe.

## Heiler: vollständige Zuordnungen für den gemeinsamen Neustart

Eislanze ← Eisranken; Kristallisierte Wasserspähre ← Eislanze; Immunität ← Erweiterung des Geistes; Heilung ← Immunität; Hoffnungsschimmer ← Erweiterung des Geistes; Aurora-Segen benötigt Heilung UND Hoffnungsschimmer. Wiederherstellung ← Heilung; Lunare Inkanation und Strahlendes Aurafeld ← Aurora-Segen; Göttliche Nova ← Hoffnungsschimmer; Permafrost ← Eislanze; Gefrierbrand und Frostschauer ← Permafrost; Assimilation ← Erweiterung des Geistes; Himmlische Aufopferung und Kuss der Aurora ← Aurora-Segen; Göttliche Heilung ← Strahlendes Aurafeld (Aurora-Segen dadurch indirekt); Das ewige Wissen ← Erweiterung des Geistes; Schwerter des Lichtes ← Göttliche Nova. Die generelle Rang-3-/Klassenmaximum-Regel bleibt gültig.

Alle Heiler-Skills außer dem Rassenskill haben damit Vorgänger. Eis-, Heilungs- und Segenzweige sind räumlich getrennt, die beiden Aurora-Voraussetzungen werden als UND geprüft. Ewiges Wissen erhält einen äußeren rechten Platz, um den Geist-Zweig optisch zu entzerren. Kräuterkundler-Lernlevel bleiben bis zu ihrer Festlegung unverändert offen.

Gemeinsame Übernahme nach dem Heiler-Durchgang: Abenteurer-/Gladiator-Korrekturen, Druiden- und Heiler-Verbindungen sowie Refresh-Fix sind installiert. 38 Backendtests und elf native Tests bestehen, einschließlich vollständiger Vier-Klassen-Geometrie und Session-Erneuerung mit abgelaufenem Access-Token. Vor dem Neustart waren alle Spielsitzungen gespeichert. Kräuterkundler bleibt wegen 17 nicht festgelegter Lernlevel unverändert.

## Druiden-Feinausrichtung, für nächsten Neustart vorbereitet

Nach Bestätigung des Heiler-Layouts bleibt der Heiler unverändert. Beim Druiden stehen Gunst der Sylphen und Bannmagie direkt unter ihrer jeweiligen senkrechten Verbindung; die letzten seitlichen Haken entfallen. Dornige Rose steht auf der Zwischenbahn zwischen Streitkolbentraining und Eislanze; die Verbindung von Eisranken läuft durch diesen Zwischenraum. Voraussetzungen, Ränge und Lernlevel bleiben unverändert. Kein Neustart während des laufenden Reviews.

## Kräuterkundler-Abgleich nach der ersten Klassenrunde

Die 17 bislang offenen Skills wurden mit dem gesamten Datenbankkatalog einschließlich deutscher/englischer Namen und Klassenzuordnungen verglichen. Keine andere Skilldefinition mit identischer Bezeichnung lieferte ein weiteres bestätigtes Lernlevel; die betroffenen Skills sind aktuell Herbalist/Witcher-exklusiv. Auf ausdrückliche Vorgabe wurde Katalysator Unrein (#205) wie Katalysator Rein (#204) auf Charakterlevel 47 gesetzt. Skillwerte, Ranggrenzen und Kosten bleiben unverändert; Datenbanksicherung liegt lokal unter tmp/before-herbalist-catalyst-unlock.json, Abgleichbericht unter data/balancing/herbalist-unlock-comparison.json. Katalog, Lernplan, Kräuterkundler-Review und Markdown sind synchronisiert. Es bleiben 16 offene Lernlevel.

Die neu angelegten Testcharaktere Lumi (Luminet), Shami (Shamane), Butschi (Butcher), Ritu (Ritualist), Schatti (Summoner) sowie Herbi haben beide Test-Questmarker. Diese werden beim nächsten Weltbeitritt berücksichtigt. Kein Neustart wurde während des laufenden Reviews durchgeführt; Druiden-Feinausrichtung bleibt für den nächsten gemeinsamen Neustart vorbereitet.

## Zweite Klassenrunde: Luminet und Butcher

Direkter Datenbankabgleich: Lumi ist Level 65, beide Questmarker sind vorhanden. 31 von 32 Luminet-Skills sind damit sichtbar; nur Geheiligte Barriere (#228) hat noch kein bestätigtes Lernlevel. Der Clientlog zeigt Lumis Weltbeitritt mit Level 1 und 14 Starter-Skills vor der nachträglichen Questfreigabe. Diese laufende Sitzung erhält die Questmarker erst beim erneuten Weltbeitritt. Keine Lernlevel wurden dafür überschrieben.

Für den nächsten gemeinsamen Neustart: Luminet Erste Hilfe (#41) benötigt Ausdauertraining (#139), Läuterung (#260) benötigt Erste Hilfe, jeweils Rang 3 nach der bestehenden globalen Regel. Beide stehen in einer senkrechten rechten Bahn. Die Waffen-Verbindung zu Erweiterung des Körpers (#45) mündet direkt von oben in das Icon, ohne den versetzten Zusammenführungspunkt; die Rüstungsverbindung bleibt seitlich. Betrifft auch Butchers gemeldeten Haken.

Zorn des Henkers (#234) ist korrekt auf Charakterlevel 65 hinterlegt. Butschi war beim Abgleich Level 63; der Nutzer bestätigte dies anschließend. Kein Datenbankeingriff nötig. Kein Neustart während des Reviews.

## Übernahme nach zweiter Klassenrunde

Auf Wunsch regulär neu gestartet: Client normal geschlossen, null offene Spielsitzungen bestätigt, Dedicated beendet und die getesteten Druiden-Feinausrichtungen sowie Luminet-Verbindungen und die Körper-Verbindung übernommen. Backend und Dedicated neu gestartet, Client über Charakterauswahl geöffnet. Zusätzlich bestätigte der Nutzer Geheiligte Barriere (#228) auf Level 37; in Datenbank, data/skills.json, Lernplan, Luminet-Review und Klassenübersicht synchronisiert. Der Live-Abruf liefert Lumi mit 32 sichtbaren Skills. Backup: tmp/before-luminet-barrier-unlock.json. Validierung: 39 Backendtests und elf native Tests erfolgreich.

## Summoner / Schatti: zweite Klassenrunde, vorbereitet

Die bestätigten Summoner-Vorgänger sind zentral in services/skillTree.js hinterlegt. Vollständige Liste in docs/balancing/classes/summoner-skills.md. Gegen den echten Datenbankkatalog geprüft: 32 Skills, kein unverbundener Nicht-Rassenskill, keine Abhängigkeitszyklen. Angriffszweig links, Armbrusttraining außen links, Sinne-/Trainingszweige in getrennten Bahnen und Seelenzweig rechts. Gute Reflexe umgeht die Pet-Grundlagen und Dash über eine eigene Zwischenbahn. Keine Lernlevel, Kosten oder Wirkungen verändert. Kein Neustart während des Ritu-Reviews.

## Ritualist / Ritu: zweite Klassenrunde

Alle bestätigten Vorgänger aus dem Review sind zentral hinterlegt. Feuer der Verdammten benötigt Reaper UND Sturm des Feuers; Arkane Aufladung benötigt Ausdauertraining UND Erweiterung des Geistes. Die übrigen Verbindungen stehen vollständig in docs/balancing/classes/ritualist-skills.md. 32 Skills gegen den Live-Katalog geprüft, alle Nicht-Rassenskills angebunden, keine Zyklen. Angriffs-, Feuer-, Reaper- und Seelenzweige auf getrennten Bahnen; Lebenssauger und Arkane Aufladung umgehen die frühen Kreatur-Skills. Der Nutzer autorisierte anschließend den gemeinsamen Neustart mit den Summoner-Änderungen.

Summoner und Ritualist gemeinsam übernommen: 42 Backendtests und elf native Tests erfolgreich, vollständige Klassen-Geometrie geprüft. Client normal geschlossen und null offene Spielsitzungen bestätigt; anschließend Backend, Dedicated und Charakterauswahl neu gestartet. Lokaler Unreal-Zwischenstand auf dev: b534f72.

## Butcher: Teilreview bis Kampfinstinkt, vorbereitet

14 bestätigte Vorgängerbeziehungen eingetragen und die frühen Angriffs-, Axt-, Körper- und Ausdauerbahnen angeordnet. Die sechs übrigen späten Skills bleiben bis zum nächsten Nutzerdurchgang unzugeordnet. Live-Katalog mit 32 Skills geprüft, keine Zyklen; Aufgeladener Schlag besitzt eine 539 Zeichen lange Beschreibung. 44 Backendtests erfolgreich. Native Layoutprüfung und gemeinsamer Build folgen mit den restlichen Verbindungen; kein Neustart ausgeführt.

## Butcher: vollständiger zweiter Review

Die sechs verbleibenden Vorgänger wurden nachgereicht: Aufladung ← Geist des Kriegers; Dämonische Schockwelle ← Schockwelle der Regeneration; Schädelspalter ← Aufgeladener Schlag; Zorn des Henkers ← Schädelspalter; Ungebrochen ← Ewiger Sieger; Blutrausch ← Kampfinstinkt. Aufladung am Ende des Körper-Zweigs ist beim nächsten visuellen Durchgang zu bestätigen. Vollständiger Katalog: 32 Skills, alle angebunden, keine Zyklen. Der Nutzer kündigte die Kontrolle nach dem gemeinsamen Neustart an.

Butcher vollständig übernommen nach 44 erfolgreichen Backendtests und elf nativen Tests. Die Geometrieprüfung fand zunächst Standhafts Linie durch Schmetterschlag; dessen Abzweig wurde von X640 auf X520 versetzt, danach gesamte Prüfung erfolgreich. Client normal gespeichert und geschlossen, null offene Sitzungen bestätigt, Backend und Dedicated neu gestartet und Charakterauswahl geöffnet. Lokaler Unreal-Stand auf dev: e45abb4.

## Schamane / Shami: vollständiger zweiter Review, vorbereitet

21 bestätigte Vorgängerbeziehungen eingetragen, alle 32 Skills angebunden und gegen den Datenbankkatalog geprüft. Sprungschlag vorläufig hinter Erdbeben nach der zuletzt genannten Variante. Keine Lernlevel oder Wirkungen verändert; Erdsäule bleibt der erste Angriff auf Level 8. Adrenalin-Verbindung läuft in einer eigenen Zwischenbahn an den Geist-Buffs vorbei. Quellen und offene visuelle Bestätigung in docs/balancing/classes/shaman-skills.md. Kein Neustart, solange Lumi noch geprüft wird.

Schamanen-Prüfung abgeschlossen: 46 Backendtests und elf native Tests erfolgreich, einschließlich vollständiger Baumgeometrie mit orthogonalen Verbindungen, ohne überlappende Icons oder Linien durch fremde Icons. Build erfolgreich, Dateien und Binaries noch nicht ins laufende Unreal-Projekt übernommen; kein Neustart.

## Luminet: vollständiger zweiter Baum-Review

Alle bestätigten Verbindungen ergänzt, 32 Skills angebunden, keine Selbstvoraussetzung bei Unerschöpfliche Hoffnung. Vollständige Liste in docs/balancing/classes/luminet-skills.md. Starter-, Hoffnung-, Barriere-, Astral- und Wissenszweige auf getrennten Bahnen; Lernlevel, Kosten und Wirkungen bleiben erhalten. Gemeinsame Übernahme mit dem vorbereiteten Schamanen nach erfolgreichem Build und Tests.

Luminet und Schamane gemeinsam übernommen: 48 Backendtests und elf native Tests erfolgreich, vollständige Baumgeometrie ohne überlappende Icons oder Verbindungen durch fremde Icons. Client normal gespeichert und geschlossen, null offene Sitzungen bestätigt. Backend, Dedicated und Charakterauswahl neu gestartet. Lokaler Unreal-Stand auf dev: 06e54d6.

## Summoner: drei visuelle Nachkorrekturen, vorbereitet

Gute Reflexe und Beweglichkeit nach links auf die vorhandene Zuleitung gerückt (X1550). Ausdauertraining → Gute Reflexe verlängert den bereits vorhandenen seitlichen Abzweig, statt separat unten zu beginnen; gerader Abschluss am Icon ohne seitlichen Haken. Keine Gnade rechts neben Scharfer Instinkt angeordnet (X940). Keine Voraussetzungen oder Werte verändert. Kein Neustart, Nutzer prüft weitere Klassen.

## Ritualist: Anschlusskorrekturen, vorbereitet

Lebenssauger gerade unter der vorhandenen Zuleitung (X1550), ohne abschließenden seitlichen Haken. Arkane Aufladung: Ausdauertraining links und Erweiterung des Geistes rechts angeschlossen; beide Voraussetzungen bleiben UND-verknüpft. Linien umgehen die frühen Kreatur- und Feuerskills. Summoner-Nachkorrekturen bleiben ebenfalls im nächsten gemeinsamen Build enthalten. Kein Neustart während der weiteren Nutzerprüfung.

## Shami: Adrenalin-Verbindung nach visueller Kontrolle

Adrenalin rechts neben Macht der Wildnis angeordnet (X1680 statt X1200). Ausdauertraining verlässt das Icon seitlich nach rechts; die Verbindung führt unter der Kreatur-Grundlagenzeile weiter nach rechts und gerade zu Adrenalin. Geschwindigkeit der Dox erhält ihren Abzweig unterhalb der gemeinsamen Adrenalin/Wildnis-Zeile. Keine Voraussetzungen oder Werte verändert; übriger Schamanenbaum bleibt wie bestätigt. Nutzer verschob sämtliche Neustarts bis zum Listenende. Butschi wurde ausdrücklich vollständig abgenommen und braucht keine erneute Prüfung.

## Schurki: fehlende Skills durch neue Testfigur ohne Questmarker

Direkter Datenbankabgleich: Schurki (Villian) war Level 65, beide Questmarker fehlten; 13 Starter-Skills sichtbar statt 32. Alle 19 späteren Lernlevel stimmen mit docs/balancing/classes/rogue-skills.md überein, keine fehlenden Definitionen. Beide Testfreigaben foundation/specialization ausschließlich für Schurki im bestehenden Herbi-Testaccount gesetzt. Backup tmp/before-schurki-test-quests.json. Anschließend liefern normaler Katalog und Dedicated-Katalog alle 32 Skills sichtbar (DiscoveryLevel 1). Level, Erfahrung, Skillpunkte und gelernte Ränge unverändert geprüft. Die laufende Dedicated-Sitzung benötigt erneuten Weltbeitritt über Speichern/Charakterauswahl; kein Unreal-Neustart. Keine Produktions-Freischaltungsregeln gelockert. Lumi wurde vom Nutzer ausdrücklich vollständig abgenommen und benötigt keine weitere Prüfung. Neustarts bleiben bis zum Listenende verschoben.

## Feierabend-Checkpoint nach den Skillbaum-Reviews

Bestätigt: Butschi und Lumi sind vom Nutzer vollständig visuell abgenommen. Weitere zuvor ausdrücklich bestätigte Klassen brauchen keinen vollständigen Wiederholungsdurchgang. Getestet sind Skillkataloge, Voraussetzungen, Freischaltungen und Baumgeometrie; die tatsächlichen Skillwirkungen im Kampf sind damit nicht als funktionsgeprüft erklärt.

Noch ausstehende Übernahme beim nächsten gemeinsam vereinbarten Neustart: Schatti (Gute Reflexe/Beweglichkeit gerade, seitlicher Ausdauer-Abzweig, Keine Gnade rechts), Ritu (Lebenssauger gerade, Arkane Aufladung beidseitig angeschlossen), Shami (Adrenalin rechts neben Macht der Wildnis und seitlicher Ausdauer-Abgang). Alle drei Korrekturen sind gemeinsam gebaut und mit elf nativen Tests einschließlich vollständiger Baumgeometrie geprüft. Quelle im Unreal-Projekt gesichert: dev 22349ba; laufende Binaries heute nicht ersetzt, kein weiterer Neustart.

Schurki erneut geprüft: foundation und specialization beide gesetzt, Level 65, alle 32 Skills normal und im Dedicated-Katalog sichtbar. Neue Weltanmeldung erforderlich, falls seine laufende Sitzung noch vor der Freigabe begann. Level, XP, Skillpunkte und gelernte Ränge unverändert. Die individuellen Schurken-Verbindungen sind noch zu besprechen. Weitere offene Klassen: Kräuterkundler (16 noch nicht festgelegte Lernlevel nach dem Katalysator-Abgleich) und Ritter (alter Knife/erarbeiteter Knight-Schlüssel noch aufzulösen). Keine automatischen globalen Questfreigaben für reguläre Spieler.

Validierung dieses Stands: zuletzt 48 gezielte Backendtests erfolgreich; nach den reinen Layoutkorrekturen elf native Tests erneut erfolgreich. Kein Push. Abschluss-Commit im Backend sichert die für Frontend/Dedicated und Skillbäume erforderlichen Quellen, Daten, Tests und Dokumentation; übrige nicht zugehörige Balance-Experimente bleiben außerhalb dieses Commits.
