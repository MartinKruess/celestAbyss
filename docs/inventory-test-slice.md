# Inventar-/Lager-Test mit Kreaturen und Tränken

Stand: 27. Oktober 2026. Lokaler Entwicklungsumfang, kein Frontend-Push.

Installationsstand der neuen Mengen-Drops (600/250/260): Am 27. Oktober um 16:34 Uhr lokal mit Sicherung installiert (`tmp/stack-drop-install/backup-20261027-163418`), anschließend Dedicated und Editor neu gestartet. Zuvor hatte Windows die unsignierte DLL mit Fehler 4551 blockiert. Nachdem der Nutzer die Windows-Einstellung selbst geändert und den erneuten Start beauftragt hat, lädt dieselbe vorbereitete DLL regulär. Native Mengenprüfung sowie 14 bestehende native Tests und 22 isolierte HTTP-Prüfungen bestanden (`tmp/stack-drop-native-after-sac.log`, `tmp/stack-drop-regression-after-sac.log`). Gesamte Aufnahmefolge 600/250/260, Doppelaufnahme, fremder Drop-Eigentümer und unverändertes Bündel bei zu wenig Platz sind automatisiert geprüft. Der Nutzer hat anschließend 500+500+112 bestätigt: 1.110 neue Tränke plus zwei vorhandene. Automatisches Aufteilen und normales Zusammenführen sind damit auch interaktiv abgenommen. Vor dem Neustart waren alle Spiel-Sitzungen geschlossen und die finale Charakterspeicherung bestätigt.

Optionale automatische Authenticode-Signierung ist an `unreal/BuildFrontendApi.ps1` angebunden: Mit konfigurierter Signieridentität beziehungsweise `-RequireSigning` werden Zertifikat, SHA-256-Signatur, Zeitstempel und Signatur geprüft. Ohne Konfiguration bleiben lokale Builds unsigniert. Zehn Signier-/Buildprüfungen bestanden. Der Nutzer hat einen Zertifikatskauf ausdrücklich abgelehnt; dieser Mengentest benötigt im aktuellen lokalen Zustand keine Signierung. Details in [Unreal-Codesignierung](unreal-code-signing.md).

## Festgelegte Regeln

- Drei passive Testwürfel auf Basis von `ACelestCreature`, jeweils Level 1 und 80 HP.
- Pro besiegtem Würfel 100 Gold, 25 XP und ein physischer Trank-Drop. Der erste abgenommene Test verwendete genau einen zufälligen Heil-/Manatrank (50/50). Für den anschließenden Stack-Grenztest ersetzt der ausdrückliche Nutzerwunsch diese Auswahl: die drei besiegbaren Würfel liefern ausschließlich Manatränke in Mengen 600, 250 und 260.
- Gold und XP werden direkt dem berechtigten Charakter gutgeschrieben. Der Trank liegt neben dem besiegten Würfel und ist nur für diesen Charakter aufhebbar. Dies ist die Regel dieses Tests, kein fertiges allgemeines Gruppen-Beuterecht.
- Die zwei bisherigen unzerstörbaren Übungsziele bleiben erhalten. Neue besiegbare Würfel tragen die Zielnummern 3 bis 5 und stehen bei X=-500, Y=450/700/950. Die Bodenhöhe wird geprüft.
- Das persönliche Lager hat 64 Plätze, gehört zum Charakter und wird über einen einfachen Block bei X=-750/Y=250 angesprochen. Der Block enthält keine fremden Inventare; Zugriffe betreffen ausschließlich den authentifizierten eigenen Charakter.

## Itembasis und Datenherkunft

`FCelestItemDefinition` enthält wiederverwendbare Itemdaten; eine Instanz verweist über `definitionId` darauf und trägt eigene Instanz-ID, Platz und Menge. Der normale Pickup-Actor verwendet dieselbe Itemkennung für Weltgegenstand und Inventar.

Die kleinen regulären Tränke wurden lesend aus `celestabyss_dev.items` geprüft: **100 HP beziehungsweise 100 Mana, Stackgröße 500, 60 Sekunden Cooldown, Mindestlevel 20**. Diese Werte stehen versioniert in `data/runtime-item-definitions.json`; `sourceItemId` erhält den Bezug auf die Datenbankvorlage. Das ist ein definierter Runtime-Katalog, kein automatischer Live-Abgleich beliebiger künftiger Items.

Fachlicher Status laut Nutzer: Die Itemüberarbeitung ist noch nicht abgeschlossen. Waffen/Rüstung wurden teilweise durchgegangen; übrige Items und zahlreiche Fragen bleiben offen. Die hier gelesenen Werte sind der vorhandene Datenstand für den begrenzten Test, keine abschließende fachliche Freigabe der regulären Tränke oder des gesamten Itemkatalogs. Die gemeinsame Itemprüfung folgt nach dem Inventar-/Lagertest und vor der vollständigen regulären Kataloganbindung.

Nach Nutzerfreigabe gibt es getrennte Level-1-Testvarianten mit denselben Wirk-, Stack- und Cooldownwerten. Die regulären Datenbankvorlagen wurden nicht verändert. Die Darstellung benötigt zunächst keine Bilder: Slots zeigen HP/MP und Menge.

Bei vollen Ressourcen wird ein Trank nicht verbraucht. Ein erfolgreicher Verbrauch reduziert den Stack genau einmal, begrenzt die Heilung auf das Maximum und setzt den Cooldown dieses Itemtyps. Cooldowns werden mit dem Charakter gespeichert und laufen anhand der tatsächlichen Zeit auch offline weiter. Dies betrifft hier Tränke, nicht die noch offene allgemeine Offline-Regel für Skillcooldowns.

## XP und Skillpunkte

Die vom Nutzer erneut bestätigten SP je erreichtem Level stehen dauerhaft in `data/balancing/skill-point-level-awards.json`: 40 Einträge, Level 1 = 0, Level 40 = 300, Summe **2.000 SP**. Nach Level 40 keine festen Level-SP. Zufällige Skillpunktbelohnungen von Monstern bleiben später zu definieren.

Der Dedicated erhält die ganze Tabelle im Statprofil. Mehrere Levelaufstiege innerhalb einer XP-Vergabe zählen alle erreichten Levelbelohnungen. Vorhandene Charaktere erhalten keine nachträgliche pauschale SP-Gutschrift.

Bei einem frischen Charakter ohne andere XP ergeben drei Würfel:

| Besiegte Würfel | Gold | Gesamt-XP | Level | Rest-XP | erhaltene Level-SP |
| --- | --- | --- | --- | --- | --- |
| 1 | 100 | 25 | 3 | 7 | 8 |
| 2 | 200 | 50 | 4 | 14 | 14 |
| 3 | 300 | 75 | 5 | 5 | 21 |

## Gemeinsamer Spieltest

1. Backend mit aktuellem Code und den lokalen Dedicated über `node unreal/StartDedicated.mjs --start` starten; der vorhandene Entwicklungsmodus erzeugt die Testobjekte. Mit einem frisch erstellten Level-1-Charakter beitreten.
2. Neue Testkreatur anklicken oder per Tab auswählen, mit T angreifen. T ist ein Entwicklungsangriff mit dem aktuellen physischen Angriffswert und Angriffstempo des Charakters; die früheren festen 100 Schaden entfallen. Die Würfel haben keine Gegenangriffs-KI. Ein toter Würfel vergibt auf weitere Treffer keine neuen Belohnungen.
3. Gold, XP, Level und SP kontrollieren. Trankbündel mit F aufheben; Weltlabel und F-Hinweis zeigen die Menge. Beim aktuellen Mengentest liefern die drei besiegbaren Würfel ausschließlich 600, 250 und 260 Manatränke. Vorhandene Manatränke im Inventar für einen eindeutigen Test ins Lager legen. Nach den Aufnahmen in dieser Reihenfolge erwartet: 500+100, dann 500+350, dann 500+500+110. Nicht zwischen den Aufnahmen verbrauchen oder auslagern.
4. Bei fehlender entsprechender Ressource den Trank im Inventar per Doppelklick oder Rechtsklick benutzen. Die vorhandene Schadens-Testplatte kann kontrolliert HP/Mana abziehen; nicht bis zum Tod darauf stehen bleiben. Der aktuelle Mengentest erzeugt keine neuen Heiltränke; dieser Verbrauch war bereits zuvor geprüft.
5. Hotbar entsperren, Trank auf F-Reihe ziehen, dann über F1–F10 oder Klick auf den Slot benutzen. Ein laufender 60-Sekunden-Trankcooldown wird eingehalten. Diagnosebericht liegt nun auf **Ctrl+F6**, damit F6 für Items frei ist.
6. Lagerblock mit F ansprechen. Inventar rechts und Lager links verwenden denselben Fensterstil mit Standard-X. Doppelklick überträgt den ganzen Stapel in die andere Richtung; Umschalt+Linksklick öffnet die Mengenwahl. Außerhalb eines geöffneten Lagers benutzt Doppelklick im Inventar weiterhin das Item. Beim Ziehen ins andere Fenster öffnet sich für mehrere Einheiten ebenfalls die Mengenabfrage; einzelne Einheiten werden direkt übertragen. Rechtsklick auf einen Lagerstack öffnet die Entnahme. Umschalt+Ziehen auf einen freien Platz teilt einen Stapel innerhalb desselben Fensters; normales Ziehen auf denselben Itemtyp führt Stapel bis zur Stackgrenze zusammen. Mengen mit OK oder Enter bestätigen; ungültige Mengen bleiben zur Korrektur offen. Beim Zusammenführen werden doppelte Schnellleistenbelegungen bereinigt.
7. Beim Goldbetrag beispielsweise 50 eingeben, „Einlagern“ drücken: nach drei Kills 250 Gold im Inventar und 50 im Lager. „Entnehmen“ verwendet ebenfalls die eingegebene Menge. Lager-X schließt nur das Lager; Inventar-X beziehungsweise Inventartaste schließen beide Fenster und eine eventuell offene Mengenabfrage.
8. Regulär ausloggen, neu einloggen und denselben Charakter laden. Mengen, Geld, Lager, Belegungen sowie XP/SP müssen erhalten sein. Auf einem anderen Charakter darf dieses Lager nicht erscheinen.

Inventar und Lager werden gemeinsam in `inventoryState` gespeichert. Der Server prüft Charakterbesitz über den bestehenden Eintritts-/Leasevertrag, Lagerreichweite/Sichtlinie, Beträge und Platzgrenzen. Revisionsprüfungen lehnen doppelte veraltete Verbrauchs-/Transferanfragen ab. Der bisherige Save-Wiederholungsmechanismus bleibt bestehen.

Die automatische Verteilung einer Menge über mehrere Inventarstapel war bereits in `AddItem` vorhanden. Neu für den Mengentest ist die replizierte Menge eines Weltbündels: Der Server übergibt nun die gesamte Menge statt immer nur einer Einheit. Der Inventarzustand wird erst übernommen und das Bündel erst entfernt, wenn die komplette Menge passt. Bei zu wenig Platz bleibt das gesamte Bündel liegen und es wird nichts teilweise gutgeschrieben. Eine wiederholte Aufnahme desselben Bündels darf keine zusätzliche Menge erzeugen. Die Stapelgrenze bleibt 500; bestehende Charakterbestände und reguläre Datenbankvorlagen werden nicht verändert.

## Prüfung und verbleibender Umfang

Gezielte Backendtests: `node --test tests/inventorySlice.test.js tests/play.test.js tests/characterStats.test.js tests/toolbarSkills.test.js`.

Isolierte Unrealprüfungen nach Build: `unreal/TestFrontendApi.ps1` für bestehende Verträge sowie `unreal/TestInventorySlice.ps1` für den neuen Ablauf. Die Tests verwenden synthetische Zustände, keine Spielerkonten. Die gemeinsame interaktive Abnahme ist gesondert festzuhalten.

Am 27. Oktober vom Nutzer im Spiel bestätigt: drei besiegte Würfel ergeben Level 5 und 21 SP ab null; zwei Mana- und ein Heiltrank erhalten; Gold ein-/auslagern und Ablehnung bei unzureichendem Guthaben funktionieren; voller HP-Vorrat verhindert Trankverbrauch. Nach Charakterwechsel hatte Herby ein eigenes leeres Lager und keinen übernommenen Gold-/Itembestand. Schurki 2 behielt beim erneuten Laden zwei Manatränke und 10 Gold im Lager. In der Nachprüfung hat der Nutzer auch den Verbrauch des letzten Heiltranks über F1 bestätigt.

Nachbesserungen aufgrund dieses Tests: Mengenwahl, Teilen/Zusammenführen, Inventarstil für das Lager, normales Eingabefeld und gekoppelte Schließregel sowie Angriff anhand der Charakterwerte. Nach Installation bestätigt der Nutzer die Mengenbedienung ausdrücklich und den gesamten Spielablauf: aufheben, innerhalb des Inventars einen Stack in zwei einzelne Tränke teilen, aus dem Lager heraus stapeln, verbrauchen, einlagern, ausloggen, erneut anmelden und entnehmen. Dieser Ablauf und die gemeinsame Abnahme des getesteten Umfangs sind abgeschlossen. Gezielte Vollbelegungs-/Parallelprüfungen sind davon getrennte technische Restprüfungen; nicht denselben Spielablauf erneut verlangen. Die Testwürfel haben weiterhin keine Gegenangriffs-KI; der Nutzer hat vereinzelt scheinbaren Schaden beobachtet, dessen Ursache in diesem Test nicht gesondert nachgewiesen wurde. Gegenangriffe und regulärer Kampf folgen mit Monster-/Kampfsystem.

Entfernen/Wegwerfen wird auf ausdrücklichen Nutzerwunsch erst bei der Itemüberarbeitung umgesetzt und blockiert diese Abnahme nicht. Jedes Item benötigt eine Regel „wegwerfbar: ja/nein“; Questitems sollen geschützt sein, weitere nicht wegwerfbare Itemarten werden dort festgelegt. Aktuell ist Wegwerfen nicht implementiert. Die spätere optische Überarbeitung ist ebenfalls vorgemerkt.

Für den aktuellen Stand genügt laut Nutzer die Platzanzeige bis 64/64 zusammen mit der vorhandenen Entwicklungsnachricht. Gestaltung und Wortlaut einer dauerhaften Rückmeldung bei vollem Inventar/Lager folgen später mit der UI-/Itemüberarbeitung; sie sind kein zusätzlicher Blocker dieses Testumfangs. Die technische Prüfung auf unverlorene Mengen und eingehaltene Stackgrenzen bleibt davon unabhängig. Aktuelle Runtime-Grenze beider kleinen Tränke einschließlich Testvarianten: 500, entsprechend dem geprüften Datenbankfeld `stacksize`; keine Änderung auf 1.000 beschlossen.

## Später: Itembelegung bei leerem Bestand erhalten

Ausdrücklicher Nutzerwunsch für die spätere Item-/Hotbar-Arbeit, jetzt nur vorgemerkt: Wird der letzte Heiltrank auf F1 verbraucht, soll die Belegung für diesen Tranktyp bestehen bleiben. Der Slot zeigt Bestand 0 ausgegraut und ist nicht benutzbar. Kommt durch einen neuen Drop beziehungsweise Aufnahme wieder derselbe Trank ins Inventar, zeigt derselbe Slot automatisch den verfügbaren Bestand und wird wieder nutzbar, ohne erneutes Zuweisen. Die Belegung muss dafür unabhängig von der Lebensdauer einer einzelnen Stack-Instanz bestehen können. Der aktuelle Stand entfernt die Verknüpfung bei leerem Stack; die Erweiterung wird auf Nutzerwunsch erst später umgesetzt.

## Abschluss Version 1

Die abschließenden technischen Prüfungen sind ebenfalls bestanden (`tmp/inventory-v1-final-build.log`, `tmp/inventory-v1-final-native.log`): Zwei Item-Einlagerungen mit derselben beobachteten Revision verändern den Bestand nur einmal; eine konkurrierende Goldanfrage mit veralteter Revision wird abgelehnt. Doppelte Gold-Einlagerung und Item-Entnahme buchen genau einmal. Bei vollem Lager beziehungsweise Inventar wird auch eine mögliche Teilauffüllung vollständig verworfen, ohne Quell-/Zielmengen zu verändern. Das sind gezielte Aufrufe an denselben autoritativen Transferpfad mit konkurrierenden Revisionen, kein gesonderter Mehrrechner-Lasttest.

Diese letzte Ergänzung betrifft ausschließlich automatisierte Testquellen. Die Spielimplementierung wurde nicht verändert und die laufende Sitzung nicht neu gestartet. Zusammen mit der bestätigten vollständigen Bedienung und dem Mengenabgleich ist der vereinbarte lokale Inventar-/Lagerumfang als Version 1 abgenommen; die Inventarkarte kann nach Version wechseln. Weitere identische manuelle Tests sind dafür nicht erforderlich.

Dieser Umfang enthält noch keine vollständige Gegner-KI, Ausrüstung, beliebigen Herstellungs-/Itemkatalog, allgemeine Lootverteilung oder vollständige Skillausführung. Wegwerfen mit Itemregeln, die Hotbarbelegung bei Bestand null und die optische Überarbeitung sind ausdrücklich spätere Erweiterungen und keine Blocker dieser Version.

## Nachfolgende Komfort-Erweiterung

Am 27. Oktober um 18:03 Uhr mit Sicherung installiert (`tmp/inventory-comfort-install/backup-20261027-180308`), Dedicated/Editor danach neu gestartet. Ergänzt auf Nutzerwunsch: Doppelklick bei geöffnetem Lager überträgt den ganzen Stapel in beide Richtungen; Umschalt+Linksklick öffnet die Mengenwahl. Bestehendes Umschalt+Ziehen zum Aufteilen bleibt erhalten. Der Mengenbutton heißt OK, Enter verwendet dieselbe Prüfung; gehaltenes Enter wiederholt die Bestätigung nicht.

Aufräumen führt im Inventar und Lager kompatible Stapel bis zur jeweiligen Grenze zusammen und schließt danach freie Plätze. Verbleibende Instanz-IDs bleiben stabil; Hotbar-Verweise auf vollständig aufgelöste Stapel folgen dem Ziel, doppelte Belegungen werden bereinigt. Geld und der jeweils andere Behälter bleiben unverändert. Auch ein bereits lückenlos belegtes Inventar aktiviert Aufräumen, wenn Stapel zusammenführbar sind. Der autoritative Aufräumvorgang erhöht die Zustandsrevision.

Automatisiert geprüft: 64 belegte Plätze mit 500, 300 und 62 einzelnen Manatränken ergeben 500+362 auf zwei Plätzen. Gemischte Heil-/Manatränke werden getrennt zusammengeführt, nicht stapelbare Items bleiben einzeln. Hotbar-Verweise bleiben gültig; wiederholtes Aufräumen ist unverändert. Klickregeln für geöffnetes/geschlossenes Lager sowie OK-Beschriftung, Enter-Validierung und Wiederholungsschutz geprüft. Build, zusätzliche Inventarprüfung sowie 14 bestehende native Tests und 22 isolierte HTTP-Aufrufe bestanden (`tmp/inventory-comfort-build-final.log`, `tmp/inventory-comfort-native.log`, `tmp/inventory-comfort-regression.log`).

Der Nutzer hat anschließend auch diese Komfortbedienung im Spiel bestätigt: einzelne Items und ganze Stapel übertragen, Teilmengen wählen sowie beide Transferrichtungen funktionieren. Damit ist die Komfort-Erweiterung zusammen mit Version 1 abgenommen. Kein Push und keine Animationsänderung vorgenommen.

## Itemauswahl und Aktionen, 18. November 2026

Im Inventar öffnet ein einfacher Linksklick nun die Iteminformationen mit den
verfügbaren Aktionen und markiert den zugehörigen Platz mit einem goldenen
Rahmen. Hovern zeigt ausschließlich die Vorschau mit Iteminformationen.
Tränke erhalten „Benutzen“, geeignetes Futter „Verfüttern · Petname“ für die
eigenen beschworenen Pets. Bei offenem Lager stehen „Einlagern“ beziehungsweise
„Entnehmen“ mit der vorhandenen Mengenwahl zur Verfügung. Nicht implementierte
Funktionen wie Wegwerfen, Zerlegen oder Rezeptsuche erscheinen nicht als Aktionen.

Ein einfacher Klick verbraucht oder überträgt keinen Gegenstand. Auch ein
Doppelklick im Inventar ohne offenes Lager öffnet die Aktionen, statt sofort
einen Trank zu verbrauchen. Umschalt+Klick und Doppelklick bei offenem Lager
behalten die zuvor abgenommenen Mengentransfers. Ziehen und Aufteilen bleiben
erhalten. Nach dem Schließen des Menüs verschwindet der Auswahlrahmen; beim
Entfernen oder Verschieben des gewählten Items wird dessen Menü geschlossen.
Die Aktionen verwenden die vorhandenen Dedicated-Anfragen und deren
Bestands-/Revisionsprüfungen. Es entstehen keine neuen replizierten Felder.

Build und InventorySlice bestanden. Die Klickprüfung bestätigt insbesondere,
dass ein einfacher Inventarklick und ein Doppelklick ohne Lager nur die Aktionen
öffnen; die bestehenden Mengen- und Stapeltransfers sind weiterhin geprüft.
Alle 41 nativen Kampfgruppen einschließlich der 13 Klassenkataloge sowie
14 HTTP-Tests mit 29 isolierten Anfragen bestanden. Zentraler Installer mit
Hashprüfung und Sicherung verwendet. Backendcode wurde nicht geändert; die
bekannten bestehenden Fehler in `tests/skillTree.test.js` (Butcher, Skill 14)
und `tests/timedDamageSimulation.test.js` (Butcher Schmetterschlag) bleiben
am Integrationsstand ausdrücklich offen.

Sichtprüfung nach normalem Dedicated-Beitritt mit Dieter: Manatrank-Auswahl
zeigt den Rahmen, Iteminformationen und „Benutzen“, ohne den Bestand von 80
Stück zu verändern. Das Futtermenü für Eisenerz zeigt „Verfüttern · Slimie“.
Hover-Vorschau und Aktionsmenü überlagern sich im abschließenden Stand nicht.
Ein Klick in einen leeren Inventarbereich schließt das Menü und entfernt den
Auswahlrahmen. Bestände von 72 Heiltränken, 80 Manatränken, sechs Giftpilzen,
sieben Eisenerz, acht Heilkräutern, acht Beeren und 17 Fleisch blieben während
der Sichtprüfung erhalten. Für diese Menüprüfung wurde keine Fütterung oder
Trankbenutzung ausgelöst. Der abschließende Stand wurde erneut gebaut und
mit InventorySlice, 41 Kampfgruppen sowie 14 HTTP-Tests geprüft und installiert.
Unreal bleibt mit offenem Inventar für den Nutzer bereit.

## Gemeinsame Itemkarte nach Bildvorlage, 18. November 2026

Die nächste Fassung verwendet eine größere, feststehende Popover-Karte neben
dem angeklickten Slot. Der Slot behält seine Größe. Die Karte verwendet den
gemeinsamen dunklen Rahmen, Akzentfarben und Spielschriften auch für ihre
Aktionsbuttons. Ein X und ein Klick außerhalb schließen die Karte; die Auswahl
eines anderen Items ersetzt die gesamte Karte einschließlich ihrer Aktionen.

Hover ist die kompakte Vorschau derselben Gestaltung. Die Reihenfolge ist
Name und vorhandenes Icon, Typ, aktuelle Menge ohne Stapelmaximum,
Voraussetzung und Verkaufswert pro Stück. Die ausführliche Karte ergänzt
Beschreibung, vorhandene Wirkungen und Verwendung. Leere oder unbekannte
Angaben werden ausgelassen; insbesondere wird keine Seltenheit erfunden.
Die beiden kleinen Testtränke zeigen ihren Namen ohne „(Test)“; interne
Itemkennungen, Katalognamen und tatsächliche Werte bleiben erhalten.

Aktionen stehen unter den Informationen. Benutzen und Verfüttern belassen die
Karte offen, solange ihr Item existiert, und aktualisieren die angezeigte Menge.
Futteranfragen verwenden dafür jeweils die aktuelle Inventarrevision.
Aufteilen verwendet die bestehende Mengenwahl und den ersten freien Platz;
ohne Platz beziehungsweise bei nur einem Stück ist die Aktion gesperrt.
Einlagern und Entnehmen verwenden ebenfalls die vorhandene Mengenwahl.
Nicht vorhandene Funktionen werden nicht als ausführbare Aktionen angeboten.
Futter zeigt weder pauschale Vertrauensboni noch versteckte Entwicklungsregeln.

Abschlussprüfung: Erneuter Build, InventorySlice, alle 41 Kampfgruppen und
14 HTTP-Tests mit 29 Anfragen bestanden. Eine zwischenzeitliche Regression
der Questkennzeichnung im Vorschautext wurde korrigiert; die vorhandene
Quest-/Verkaufssperrenprüfung bleibt erhalten. Der finale Stand ist mit
Hashprüfung und Sicherung installiert. Normaler Dieter-Beitritt mit 26 Werten,
32 Skills, Begleitern und HUD bestätigt.

Im Livebild zeigt der Manatrank seinen Namen ohne Testzusatz, 80 Stück ohne
Stapelmaximum, die tatsächliche Wirkung und spielseitig gestaltete Buttons.
Die ausführliche Karte steht neben dem Raster und verändert keine Slotgröße.
Der direkte Wechsel von einer offenen Heilkrautkarte zur Giftpilzkarte ersetzt
Name, Beschreibung, Verkaufsinformation und Aktionen vollständig; alte
Trankwirkungen bleiben nicht stehen. Vorschau und Karte überlagern sich nicht.
Die eigene Sichtprüfung hat keine Trankbenutzung, Fütterung oder Aufteilung
bestätigt und keine Gegenstände verbraucht. Anschließend hat der Nutzer die
laufende Sitzung wieder übernommen. Die beiden oben dokumentierten bestehenden
Backendfehler bleiben unverändert offen; Backendcode wurde nicht geändert.

Itemkarten am 19.11.2026 vereinfacht: Voraussetzung Stufe 1 wird in Vorschau
und fester Karte vollständig ausgeblendet; höhere Stufen bleiben sichtbar.
Links steht der Verkaufswert als kleine gezeichnete Goldmünze mit Zahl, rechts
die Menge. Der Wert gilt weiterhin für ein Exemplar, enthält aber keinen Zusatz
„pro Stück“ und keinen weiteren Hovertext. Unverkäufliche Items bleiben
ausdrücklich als „Nicht verkaufbar“ gekennzeichnet. Die Mengenaktualisierung
nach Inventaränderungen verwendet weiterhin dasselbe ItemAmount-Element.

Pet-Karten nennen den eigenen Namen einmal als Überschrift, darunter die Art
und das Petlevel. Ist die Art bereits die Überschrift, steht darunter nur das
Level. Die vollständige Petbeschreibung steht in der Beschreibung; die
Verwendung enthält nur die Anleitung zum Verschieben in die Formation. Die
ausführlichen Formations-Hovertexte bleiben unverändert. Spielregeln, Preise,
Beschwörungsvoraussetzungen und Replikationsfelder wurden nicht geändert.

Prüfung dieses Standes: Build, bestehender InventorySlice-Test, alle 41
CombatReuse-Gruppen sowie 14 native Frontend-Tests mit 29 HTTP-Anfragen bestanden.
Nach regulärer Abmeldung (keine aktive Spielsession) mit Hashprüfung installiert.
Dieter ist normal mit Werten, vollständigem 32er-Katalog und HUD beigetreten.
Vorschau und feste Karte des vorhandenen Wolfs Gustus sichtbar geprüft: einmaliger
Name, Art und Petlevel, Münze mit 2000 links, Menge 1 rechts, keine Stufe-1-
Voraussetzung, kein Stückpreiszusatz; Beschreibung und Formationsanleitung sind
getrennt. Keine Gegenstände verbraucht und kein Pet verkauft. Die Karte bleibt
geöffnet. Die bereits dokumentierten zwei Backendfehler sind unverändert;
für diese Darstellungsänderung wurde die Backend-Gesamtsuite nicht neu ausgeführt.

Weitere Vereinfachung am 19.11.2026: Inventar und Lager zeigen im Fußbereich
die gemeinsame Goldmünze mit Zahl sowie nur belegte/maximale Plätze als Zahlen.
Die Filter heißen im Hover „Alle Gegenstände“, „Ausrüstung“ und „Materialien“;
Aufräumen verwendet ebenfalls nur diese kurze Bezeichnung. Die Goldmünze wird
von Itemkarte und Fußbereich über denselben lokalen UI-Baustein gezeichnet.

Petkarten oben links zeigen nur den Namen, ohne Formationsnummer und ohne
Level. Ihre Lebensbalken füllen die verfügbare Innenbreite der Kästchen.
Als erster Entwurf tragen die Formationskarten unten rechts einen kleinen
Levelkreis rechts unten; die Zahl kommt aus dem vorhandenen Petdatensatz und
wird auch für nicht beschworene Pets angezeigt. Die Petnamen in der Welt
enthalten keinen Stufenzusatz. Wilde Monsteranzeigen bleiben unverändert.
Es entstehen keine neuen replizierten Felder; Auswahl und Beschwörung bleiben
unverändert.

Abschluss dieses HUD-Entwurfs: Build, InventorySlice, alle 41 Kampfgruppen und
14 native Frontend-Tests/29 isolierte HTTP-Anfragen bestanden. Nach bestätigter
Abmeldung installiert und normaler Dieter-Beitritt mit Werten, vollständigem
32er-Katalog und HUD geprüft. Im Livebild füllen die Lebensbalken oben die
Kästchenbreite, Formationskreise zeigen 15/15/17, Weltlabels nur Ironie und
Slimie. Inventarfuß sichtbar mit „10 / 64“ und Münze plus 26 geprüft; das Lager
nutzt denselben Fußbereich, wurde hier nicht separat sichtbar geöffnet.
Auswahl, Fütterung und Verkäufe wurden für diese Sichtprüfung nicht ausgelöst.
Der Nutzer sammelt weitere Ideen: etwas mehr Slime-Transparenz als im aktuellen
Stand, jedoch deutlich weniger als im ersten blassen Entwurf. Materialien
wurden in diesem HUD-Schritt nicht verändert. Die bekannten Backendfehler
bleiben unverändert; keine erneute Backend-Gesamtsuite für diese UI-Anpassung.

Größenentwurf: Das gesamte HUD oben links wird mit Faktor 0,8 um seinen
linken oberen Ursprung verkleinert, einschließlich Rahmen, Schriften, Petkarten
und angehängter Abzeichen. Pet-Lebensprozente verwenden zusätzlich Schriftgröße
8 statt 9. Die langen Lebensbalken behalten ihre relative Innenbreite.
Die Formationskarten sind in beiden Dimensionen um 5 Prozent verkleinert;
Porträts 45,6 statt 48, Karten 98,8 × 70,3 statt 104 × 74 UI-Einheiten.
Formationsnamen verwenden Größe 9 statt 10; Levelzahlen bleiben lesbar bei 11.
Die ausbalancierten seitlichen Abstände halten die Aktionsplätze zentriert.
Hotkey-/XP-Leiste und ihre XP-Auslese liegen gemeinsam fünf UI-Einheiten tiefer;
deren Größen und innere Abstände bleiben unverändert. Slime-Materialien bleiben
unverändert beim bisherigen Stand.

Prüfung des Größenentwurfs: Build, InventorySlice, alle 41 CombatReuse-Gruppen
und 14 native Frontend-Tests/29 HTTP-Anfragen bestanden. Nach bestätigter
Abmeldung mit Hashprüfung installiert. Dieter ist normal mit Werten, 32 Skills
und HUD beigetreten. Das kompaktere obere HUD, die kleinere Prozentanzeige,
die kleineren Formationskarten und ihre lesbaren Levelkreise wurden im Livebild
geprüft; Hotkeys und XP-Leiste bleiben zentriert und liegen etwas tiefer.
Keine Spielwerte oder Replikationsfelder geändert. Das Spiel bleibt für den
Größenvergleich geöffnet. Die bekannten zwei Backendfehler bleiben unverändert;
die Backend-Gesamtsuite wurde für diese UI-Skalierung nicht erneut ausgeführt.
