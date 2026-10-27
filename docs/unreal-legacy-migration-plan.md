# Alte Unreal-Anbindung: Befund und Übernahmeplan

Stand: 25. Oktober 2026. Ziel ist die Übernahme des Account- und Charakterablaufs in das neue UE-5.8-Projekt. Kein Spielstart, keine Datenänderungen am Backend und keine Übernahme alter Spielsysteme während dieser Bestandsaufnahme.

Umsetzungsstand: Die **Frontend-API-Komponente** und **Dedicated-API-Komponente** liegen unter `unreal/Plugins/CelestFrontendApi` und im neuen Unreal-Projekt. Login, Charakterverwaltung, Eintritt, Speichern, Character-Stats und zwei vorläufige Widgets sind implementiert. Editor-Build, sieben native Tests mit 18 isolierten HTTP-Anfragen bestehen ohne Spielstart. Die geprüften Binaries sind ins Frontend-Projekt übernommen. Ein echter UI-/Netzwerk-/Spieltest bleibt offen. Details und konkrete Speichergrenzen: `unreal/Plugins/CelestFrontendApi/README.md`.

Noch zu sichten: Skill Tree samt Lern-/Freischaltlogik; weitere Funktionen der alten GameInstance und verwandter Framework-Blueprints; alte Project Settings insbesondere Input/Hotkeys. Referenzen und Regeln einzeln übernehmen, keine komplette alte Projektkonfiguration importieren. Der aktuelle Separate-Server-Start erfolgt über den Editor mit `-server`; ein eigenständiges paketiertes Server-Build ist ein weiterer Arbeitsschritt. Maps-&-Modes-Sollwerte stehen als Zusammenführungsvorlage unter `unreal/Config/DefaultEngine.ini`.

## Ergänzung: Skills und abschließender Abgleich vor dem ersten Spieltest

Zusätzlich lesend exportiert: `_main/SkillFuncLib`, `SkillFunctionLib`, `skillSystem/NewFunctionLibrary`, `CelestGameMode`, `GameInstance_Interface`, `skillSystem/Skilltree_Widget`. Alle sechs Exporte erfolgreich; Rohdaten und Graph-/Aufrufindex unter `outputs/legacy-final-audit/`. Kein altes Asset gespeichert. Der isolierte Exportprozess kann wegen alter Blueprint-Compilerfehler trotzdem einen Fehlerstatus liefern; Einzelresultate wurden geprüft.

`SkillFuncLib` enthält alte klassenspezifische Formeln, `NewFunctionLibrary` die früheren Klassen-/Rassen-/Skillzuordnungen; `SkillFunctionLib` nur den Graph `NewFunction_0`. `Skilltree_Widget` enthält Erzeugen/Laden des Baums sowie `SubtractSkillpoints` und `UpdateSkillpoints`. Diese alten Berechnungs-/Lernpfade werden nicht ungeprüft in den Client übernommen. Aktuelle Skilldefinitionen werden beim Dedicated-Eintritt aus MongoDB geladen, auf Klassenvariante/Lernlimit/erste SP-Kosten normalisiert und nur an den Besitzer repliziert. Es werden noch keine Lernaktionen oder Skilleffekte ausgeführt. Gemeinsame `currentSkillLv`-Vorlagenwerte gelten nicht als individuell erlernte Stufen; diese werden ausdrücklich als noch nicht angebunden angezeigt.

Im alten Input: C Characterstats, K Skilltree, I Inventory, Q Questboard, Alt+Q CharEQ, B Craft, P PetForma, Alt+C Cashshop, O Option, E Interact, dazu Bewegung/Sprung/Zoom/Run. Für die bereits vorhandenen Anzeigen sind C/K übernommen; Escape/M Spielmenü und F6 Datenbericht ergänzt. Die fünf ActionMappings für vier Aktionen stehen in den neuen Project Settings > Input und in `unreal/Config/DefaultInput.ini`. F8 wurde nach dem echten Test wegen des Editor-Possess/Eject-Konflikts verworfen; Escape beendet im Editor PIE, deshalb M als zusätzliche Menübelegung. Bewegung/Sprung bleiben im Enhanced-Input-Template. Die anderen Tasten bleiben Aufgaben ihrer späteren Systeme und bekommen keine irreführenden leeren Aktionen.

Die GameInstance-Schnittstelle umfasst Menü/Optionen/Loading, Charakterauswahl, Session-/Serverbeitritt und SaveGameCheck. Account-/Charakterfluss, Fehlerbehandlung, Eintritt und Speicherung übernimmt der neue Aufbau. Alte Session-/WebSocket-Proxylogik ersetzt nicht die neue Dedicated-Replikation. `CelestGameMode` enthält zusätzlich Währung/Weltzeit (`Coin_Currency`, `OnRep_SunStartTime`) und lokale Save-/Load-/Restart-Pfade. Als offene spätere Systeme festgehalten: Währung, Weltzeit, Options-/Ladeoberflächen, Inventar/Ausrüstung, Lernen/Freischalten und eigentliche Skillausführung. Für den heutigen Test von Anmeldung, geladenen Werten/Skills und Anzeige sind daraus keine weiteren Altbausteine erforderlich; das ist keine Behauptung, das gesamte alte Spiel sei bereits migriert.

Nutzer hat einen eigenen lokalen Testaccount und das Verwerfen der bereits vorher ungespeicherten Änderung an `BP_ThirdPersonCharacter` beim Schließen des alten Viewers freigegeben. Testaccount und Hunter-Testcharakter wurden über die normalen Backend-APIs angelegt. Zugangsdaten liegen ausschließlich unter ignoriertem `tmp/skills-smoke-account.json`; nicht in Assets, Logs oder Reise-URLs. C++-Build, sieben native Tests samt 18 isolierten HTTP-Aufrufen und 34 gezielte Node-Tests bestanden. Der echte Spieltest wird davon getrennt dokumentiert.

Echter Test inzwischen durchgeführt: eigener Hunter, Login über Frontend-API-Testtreiber, sichtbare Auswahl/Spielen, separater Dedicated, Spawn, 24 Statwerte/32 Skills vollständig am Besitzer-Client, K-/C-Darstellung. „Speichern und abmelden“ über M und den Menübutton bestätigt; danach Rückkehr zum Login und lesend geprüfte Speicherung/Freigabe in MongoDB. Details und verbleibende Grenzen im Plugin-README. Eine im Test entdeckte UIOnly-Fokusfehlermeldung wurde korrigiert; ein Test mit mehreren gleichzeitigen Spielern ist weiterhin offen.

## Grundlage und Grenzen der Prüfung

Quelle: `MartinKruess/Celest_Abyss`, Commit `6d2c35c` vom 28. Juli 2024, ursprüngliche Engine 5.2. Sichtkopie: `D:\Projects\Celest_Abyss_viewer`; neues Projekt: `E:\CelestAbyss_UE\CelestAbyss`.

Zehn Blueprints wurden mit Unreal 5.2 als Text einschließlich Graphen, Pins und Verbindungen exportiert und hinsichtlich der Backend-Aufrufe untersucht:

- `_main/GameInstance` und `_main/GameInstance_FuncLib`
- `BP_WDG_Login/widgets/Login_WDG`, `CharacterSwitch_WDG`, `characterCreation_WDG`, `InfoBox_WDG`, `charMasterBTN`, `charPreview_WDG`
- `BP_WDG_Login/Level/LoginGameMode`
- `ThirdPerson/Blueprints/BP_ThirdPersonCharacter`

Die ursprüngliche Projekteinstellung verwendet `_main/GameInstance`. `BP_WDG_Login/instance/main_gameInstance` ließ sich im Export nicht laden und wurde übersprungen. Der Map-Level-Blueprint, sämtliche Inventar-/Skill-Interna, Datentabelleninhalte und eine Laufzeitvalidierung sind nicht Teil dieses abgeschlossenen ersten Backend-Durchgangs. Ein fehlendes Asset beim erweiterten Export führte zunächst zu einer Assertion; nach einer Null-Prüfung wurden die übrigen Exporte erfolgreich abgeschlossen. Der Export-Commandlet meldet wegen vorhandener Blueprint-Compilerfehler weiterhin einen Fehlerstatus; das ist keine Bestätigung eines lauffähigen alten Projekts.

Die lokalen Rohbelege liegen in `outputs/legacy-audit/`: zehn `.t3d`-Exporte, `export-results.json`, `graph-index.json` und `backend-flows.json`. Die Hilfsdateien und Exporte werden durch die vorhandene `.gitignore` ausgeschlossen. Originalassets wurden durch die Exportschritte nicht gespeichert. Die Editor-Sichtkopie kann unabhängig davon bereits automatisch erzeugte Autosaves enthalten.

## Konkrete Befunde

| Bereich | Vorhandener Ablauf | Entscheidung |
| --- | --- | --- |
| Login | `Login_WDG` ruft `GameInstance.LoginEvent` auf. VaRest sendet POST mit JSON-Feldern `username`, `password`; Callback `authPlayer` liest Token und `userData`. | Bedienablauf und Layout als Vorlage behalten; Transport, Datentypen und Antwortauswertung neu anbinden. |
| Loginfehler | `checkLoginStatus` prüft `isBanned`, `isLogedIn` und einen nichtleeren Token; erzeugt InfoBox-Widgets. | Informationsanzeige als Vorlage behalten. Statt dieser alten Antwortfelder HTTP-Status und heutige Fehlercodes auswerten. |
| Charakterliste | Alte Login-Auswertung liest `_id`, `characters`, `isOnline` aus `userData`; Charakterauswahl baut darauf auf. | Liste nach erfolgreichem Login explizit vom Backend laden. Aktuell fehlt dafür GET `/characters`; der Login liefert keine Liste. |
| Charakter laden | `getCharacterData` sendet GET `characters/` plus gespeicherter Charakter-ID. `JSONtoCharData` verteilt Antwort auf `currentChar`, Attribute, Skills und Oberfläche. | Auswahl-ID und UI-Ablauf behalten; aktuelle Antwort in definierte Strukturen einlesen. Alte Skill-/Attributobjekte nicht pauschal übernehmen. |
| Charakter erstellen | `CreateCharacter` sendet POST `characters/` mit `accountID`, `charName`, `class`. Antwort wird über `ReLoopCharData` wieder an `authPlayer` übergeben. | Nur Name und gültigen Klassenschlüssel senden. Eigentümer ergibt sich aus dem Token. Erfolgsantwort separat behandeln; sie ist keine Loginantwort und enthält keinen neuen Token. |
| Charakter löschen | `DeleteCharacter` sendet DEL an `characters/` plus ID; eigener Callback `CustomEvent`. Auswahl-Widget ruft dieses Event auf. | UI-Auswahl und Bestätigungsablauf vor Übernahme prüfen; DELETE mit Bearer-Token, Antwort abwarten und Liste aktualisieren. Keine echte Löschung während der Analyse ausgeführt. |
| Logout | `Logout` sendet POST `user/logout/`. Das verbundene JSON enthält `token`, `userID`, `characterID`, `inventory`, `skills`, `Options`; Callback `LogoutResHandler` endet nach `SetRequestObject`. | Sitzung beenden und lokale Sitzungsdaten bereinigen. Nicht als Speichervorgang behandeln. Heutige erfolgreiche Antwort ist 204 ohne JSON-Body. |
| Speichern | `GameInstance_FuncLib.saveCharacterData` kopiert Eingaben in lokale Funktionsvariablen und gibt sie zurück. Dort ist kein HTTP- oder Datenbankaufruf vorhanden. | Nicht mit dauerhafter Speicherung verwechseln. Separate Speicherarchitektur für Spielserver und Backend später definieren. |
| Timing | Charaktererstellung verwendet nach dem Aufruf `Delay 0.2`; Charakterauswahl enthält einen `Delay 2.0`. | Auf echte Abschlussereignisse umstellen. Wartezeiten garantieren keine abgeschlossene Netzwerkanfrage. |
| Spielzustand | GameInstance und Character enthalten auch Stats, Skills, Proxy-/Positionslogik und WebSocket-Bezüge. | Nicht in den Account-/Charakterclient kopieren. Bewegung über spätere Unreal-Spielserver-Replikation; Backend-WebSocket für Chat getrennt halten. |

Die fünf zentralen alten REST-Aufrufe verwenden VaRest `CallURL`. Im geprüften Ausführungspfad wird kein heutiger `Authorization: Bearer ...`-Header aufgebaut. Ein Token im alten JSON-Body ersetzt diesen Header nicht.

`GameInstance` ist eine lokale Instanz pro Client bzw. Serverprozess. Ein dort als „Not Replicated“ ausgewiesenes Login-Event ist für sich kein Multiplayerfehler. Entscheidend ist die Trennung von lokaler Oberfläche, Backend-Authentifizierung und autoritativem Spielzustand.

## Heutiger Backend-Vertrag

Gelesen wurden insbesondere `routes/userRoutes.js`, `security/userControllers.js`, `security/sessions.js`, `routes/characterRoutes.js`, `controllers/characterController.js`, `services/characters.js`, `security/access.js` und `services/characterPolicy.js`.

| Operation | Heutiger Vertrag |
| --- | --- |
| Login | POST `/user/login`, `{username,password}`. Erfolg 200 mit `token`, `tokenType`, `expiresIn`, `refreshToken`, `refreshExpiresAt`, `userData`. `userData` enthält derzeit `_id`, `username`, `language`, `maxChars`, aber keine Charakterliste. |
| Refresh | POST `/user/refresh`, `{refreshToken}`. Refresh-Token wird rotiert; neue Antwort vollständig übernehmen. |
| Logout | POST `/user/logout`, Bearer-Token. Erfolg 204 ohne Body. |
| Alle Sitzungen beenden | POST `/user/logout-all`, Bearer-Token. Erfolg 204. Nicht automatisch beim gewöhnlichen Logout aufrufen. |
| Charakterliste | GET `/characters`, Bearer-Token. Zusammenfassungen des authentifizierten Accounts: `_id`, `charName`, `class`, `race`, `server`, `level`. Keine Inventar-/Skill-Population. |
| Laden | GET `/characters/:id`, Bearer-Token; Eigentum wird serverseitig geprüft. |
| Erstellen | POST `/characters`, Bearer-Token, `{charName,class}`. Erfolg 201 mit `characterID` und aktualisiertem `userData` einschließlich Charakteren. Account-ID, Rasse, Inventar und Fortschritt werden serverseitig bestimmt. |
| Löschen | DELETE `/characters/:id`, Bearer-Token. Erfolg 200 mit aktualisiertem `userData`. |
| Spielstand speichern | Kein allgemeiner authentifizierter Client-Endpunkt zum Überschreiben von Inventar, Skills, XP und Stats vorhanden. Nicht stillschweigend neu einführen. |

Beispiele vorhandener Fehler: `INVALID_CREDENTIALS` (401), `ACCOUNT_BANNED` (403), `INVALID_SESSION` (401), `CHARACTER_NOT_FOUND` (404), `CHARACTER_NAME_EXISTS` (409). Einträge als vollständigen Vertrag pro Operation behandeln, nicht aus alten Bool-Feldern rekonstruieren.

## Empfohlener neuer Aufbau

Eine kleine C++-Integration mit Blueprint-Schnittstelle ist hier sinnvoll: HTTP, JSON, Sitzung und einheitliche Fehlerbehandlung werden einmal umgesetzt; Login und Charakterauswahl bleiben nachvollziehbare Blueprint-/Widget-Abläufe.

Bausteine des neuen Aufbaus; der aktuelle Stand ist im Plugin-README dokumentiert:

- `UCelestFrontendApiSubsystem` als `UGameInstanceSubsystem`: konfigurierbare Basis-URL, Sitzungszustand, Token nur im Arbeitsspeicher, getrennte Operationen für Login, Refresh, Logout und Charaktere. Überlebt Mapwechsel. Kein automatischer Login im Konstruktor oder beim Öffnen eines Assets.
- Ein gemeinsamer HTTP-Helfer: JSON-Serialisierung, Bearer-Header, Zeitlimit, Behandlung von 204, Transportfehlern, HTTP-Fehlercodes und ungültigen Antworten. Keine Passwörter, Token oder vollständigen Auth-Bodies im Log.
- Blueprint-aufrufbare asynchrone Aktionen, z. B. `Login`, mit Eingaben `Username`, `Password` und Ausgängen `OnSuccess`, `OnFailure`. Strukturierte Antworten und Fehler statt VaRest-Objekten.
- Kleine UI-Blueprints: Eingaben prüfen, Knopf während der Anfrage sperren, Aktion aufrufen, auf Erfolg/Fehler reagieren. Login, Charakterauswahl und Charaktererstellung bleiben getrennt.
- Getrennte Fehler für „Sitzung beendet“ und „Spielstand gespeichert“. Clientseitige Datenansichten sind kein Beleg für Datenbankpersistenz.

Einzelne UI-Bäume und passende Darstellungsfunktionen können nach Abhängigkeitsprüfung gezielt übernommen werden. Die Unreal-5.8-Buildumgebung ist eingerichtet. Login, Refresh, Logout und Charakteroperationen sind als asynchrone Blueprint-Aktionen verfügbar. `UCelestFrontendFlowSubsystem` verbindet sie mit dem Eintritt über `ACelestPlayerController` und dem autoritativen Laden/Speichern im Dedicated Server. Die Verbindung zum Login-Widget verwendet `UCelestLoginWidget`; die vorläufigen Charakteroberflächen werden von `UCelestFrontendWidget` aufgebaut. UI, Replikation, Spawn und echte Datenbankabläufe bleiben gesondert zur Laufzeit zu prüfen. Kein Spielstart wurde dafür durchgeführt.

## Arbeitsfolge und überprüfbare Ergebnisse

Stand 25. Oktober 2026: Login, Charakterverwaltung und der anschließende Dedicated-Ablauf sind als zusammenhängender erster Durchlauf implementiert. Der neue Frontend-Controller bettet `/Game/UI/WBP_Login` ein und zeigt eine vorläufige Charakterauswahl/-erstellung. Ein einmaliges Ticket verbindet die gewählte Charakter-ID mit der Dedicated-Verbindung. Nach Prüfung lädt der Dedicated die Charakterdaten, erzeugt die Spielfigur und repliziert Charakter-ID und Fortschritt. Position, Level, Erfahrung, Skillpunkte und Moral werden periodisch sowie vor normalem Verlassen gespeichert. Inventar/Skills werden damit nicht überschrieben. Die lokale Serverkonfiguration und ein Launcher sind vorbereitet, der Dedicated wurde nicht gestartet. Sechs native Tests mit 18 isolierten HTTP-Anfragen und 26 gezielte Backend-Tests sind bestanden. Kein Play/Simulate und keine echten Charakteränderungen. Der echte UI-/RPC-/Spawn-/Replikationsablauf bleibt ausdrücklich für den gemeinsamen Test offen. Details, Speichergrenzen und Startbefehle stehen im Plugin-README.

1. **Diesen Befund als Ausgangspunkt verwenden.** Die Rohgraphen sind lesbar gesichert. Kein weiteres zufälliges Kopieren aus dem alten Projekt.
2. **Login-Modul erstellen.** Zuerst nur Login, Sitzung, Fehler und Logout. Kein Character, Inventar oder Spielserver nötig. Bestehenden Health-Check behalten.
3. **Login-UI gezielt nachbauen oder übernehmen.** Neuer Eventgraph: Klick → Eingaben lesen → `Login` → Erfolg zur Charakterauswahl, Fehler zur Infobox. Keine Zeit-Delays als Synchronisation.
4. **Charakterliste im Backend ergänzen.** GET `/characters` nur für den authentifizierten Account; klar definierte Zusammenfassung statt kompletter Inventar-/Skill-Population. Eigentumsprüfung durch serverseitigen Account-Filter. Tests gegen fremde Accounts und leere Listen.
5. **Charakterverwaltung anbinden.** Laden, Erstellen und Löschen als getrennte Aktionen. Liste erst nach erfolgreicher Antwort aktualisieren. Alte Klassenauswahl an gültige Backend-Schlüssel anpassen.
6. **Speicher- und Spielserverarchitektur gesondert umsetzen.** Persistente Fortschritte aus vertrauenswürdigen Spielserver-Aktionen; kein frei beschreibbarer Client-Spielstand. Alte Inventar-, Skill- und Levelsysteme erst dann separat bewerten.

Bis zur ausdrücklichen Änderung der Vorgabe: **kein Play/Simulate in irgendeinem Editor**. C++-Build und Blueprint-Kompilierung können getrennt geprüft werden. Laufzeitprüfungen werden vorbereitet und später gemeinsam mit nur einer aktiven Spielsitzung durchgeführt; echte Charakterlöschungen benötigen einen ausdrücklich dafür vorgesehenen Testcharakter.

Erfolgskriterien für Schritt 2: native Kompilierung bzw. Blueprint-Kompilierung, gültige Antwortmodelle, Loginfehler ohne verlorene UI, keine geheimen Werte im Log, Logout akzeptiert leeren 204-Body. Erfolgskriterien für die spätere Laufzeitprüfung: Login → Charakterliste → Charakter laden sowie Fehlerfälle ohne Zeit-Delays und ohne Clientkontrolle über Fortschrittswerte.

## Offene Punkte nach dem ersten zusammenhängenden Ablauf

- **Gemeinsamer Spieltest:** Dedicated separat starten, ein Frontend öffnen, Login/Erstellen/Auswahl/Eintritt prüfen, bewegen, speichern und zurückkehren. Danach erneut laden und Position/Fortschritt prüfen. Anschließend zwei Frontends für Replikation und den Schutz gegen doppelte Charakterbelegung prüfen. Bis zur Freigabe nicht durchgeführt.
- **Noch keine paketierten Builds:** Der vorbereitete Launcher nutzt den vorhandenen Editor im Dedicated-Modus. Eigenständige Client-/Serverpakete, deren Cook-Einstellungen und Verteilung sind gesondert offen.
- **Inventar und Ausrüstung:** Der alte Character enthält `AddItem`-Anschlüsse; die vollständige Logik ist verteilt und noch nicht als System übernommen. Zuerst Datenfluss, Item-ID, Slots, Mengen und Equip-Aktionen abgleichen. UI und geprüfte Darstellungsfunktionen können Kandidaten zur Übernahme sein; Spielzustandsänderungen gehören in den Dedicated.
- **Attribute, Skills und Level:** Exportierte Funktionen wie `AdjustHP`, `HP_Reg_Function`, `increase LV&Skill Point`, `TameSkills` und `Get Stats` bleiben Referenzen. Aktuelle Regeln zuerst mit Backend und Balancing abgleichen. Die neue Persistenz lädt/speichert nur bestehende Grundwerte; sie implementiert noch kein Kampf-, Skill- oder Belohnungssystem.
- **Gesamtsuite:** 485/549 Tests bestanden, 64 Fehler in Skill-/Balancing-/Beschreibungsbereichen. Der vollständige Lauf ist unter `tmp/backend-play-tests.log` protokolliert. Diese Bereiche wurden für den neuen Ablauf nicht angepasst. Die 26 gezielten Verbindungs-/Rechte-/Persistenztests und sechs Unreal-Tests sind grün.
- **Crafting, Cashshop und weitere Fenster:** Nach den grundlegenden Inventar-/Ausrüstungsaktionen einzeln bewerten. Noch keine Übernahmeentscheidung allein aufgrund vorhandener alter Widgets treffen.

Der neue Ablauf ist die Arbeitsgrundlage für diese Bewertung. Die alte GameInstance mit VaRest und die frühere Positionsübertragung werden nicht parallel als zweiter Anmelde-/Spielzustandspfad eingebaut.

## Erste Prüfung der alten Charakterwerte und Inventar-Abhängigkeiten

In Unreal 5.2 wurden `BP_ThirdPersonCharacter` und `AllStatsComponent` geöffnet, ohne Play/Simulate und ohne die alten Assets zu speichern. Zusätzlich wurde ein begrenzter, rein lesender Export gestartet. Die gesicherten Graphen und der statische Befund liegen unter `outputs/legacy-systems-audit/`; `stats-review.json` enthält die aus den Pins rekonstruierten Zuweisungen. Es sind keine neuen Spielsysteme in das aktuelle Projekt kopiert worden.

| Baustein | Gelesener Befund | Entscheidung für die Übernahme |
| --- | --- | --- |
| Aufbau der Attribute | `AllStatsComponent` trennt Basiswerte, Waffen-, Schmuck-, Rüstungs-, Seelen-, Gürtel- und passive Beiträge in eigenen Variablen und `Set...`-Funktionen. | Die Aufteilung als fachliche Referenz behalten. Regeln und Werte gegen heutige Klassen-/Balancing-Daten prüfen, anschließend in einer autoritativen Dedicated-Komponente umsetzen. |
| Besitzer und Initialisierung | `BeginPlay` der Stat-Komponente verwendet `GetPlayerCharacter(0)` und holt Primärattribute aus der alten GameInstance/VaRest-Struktur. | Diesen Anschluss ersetzen: tatsächlicher Komponentenbesitzer bzw. zugehöriger PlayerState und die vom Dedicated geladenen Charakterdaten. Spielerindex 0 identifiziert nicht zuverlässig den Besitzer bei mehreren Spielern. |
| Replikation | Von 123 exportierten Blueprint-Variablen ist nur `LvData` mit dem Replikationsflag markiert. Gesundheits-, Mana- und Ergebniswerte haben dieses Flag dort nicht. In den geprüften Stat-Graphen wurden keine Authority-/Server-Prüfnodes gefunden. | Kein Beleg für eine fertige Multiplayer-Stat-Komponente. Berechnung auf dem Dedicated, gezielte Replikation der benötigten Ergebnisse und getrennte UI-Benachrichtigung neu vorsehen. Daraus folgt keine pauschale Aussage über sämtliche alten Blueprints. |
| HP/MP und Regeneration | Im Charakter bestehen getrennte Funktionen `AdjustHP`, `HP_Reg_Function`, `MP_Reg_Function`; die Gesundheitsänderung wird zwischen 0 und MaxHealth begrenzt. | Das Muster aus Änderung, Begrenzung und Anzeige ist verwendbar. Konkrete Regenerationswerte und Intervalle aus dem heutigen Regelwerk nehmen und serverseitig ausführen. |
| Formeln | Alte Graphen setzen etwa `MaxHealth = Vita * 33 + BaseHealth`, `MaxMana = Wis * 23 + BaseMana`; Angriffstempo und mehrere Kampfwerte werden auf Ganzzahlen abgeschnitten. | Diese Formeln sind ein belegter Altstand, keine automatische neue Vorgabe. Besonders Tempo-/Chance-Einheiten und Rundung mit den heutigen Regeln abgleichen. |
| Passiver Intelligenzbonus | `SetInt` addiert `Passiv_Int` bereits zum ausgegebenen Intelligenzwert. Dieser Wert fließt in `SetMAttack`, das `Passiv_Int` nochmals addiert. | Konkreter Verdacht auf doppelte Berücksichtigung bei einem von 0 verschiedenen Bonus. Vor einer Übernahme mit einem kleinen Zahlenbeispiel prüfen und im neuen Modell eindeutig einmal anwenden. Keine alte Formel stillschweigend repariert oder kopiert. |
| Level und Skillpunkte | Die alte CSV beginnt bei 22 benötigten XP und 2 Skillpunkten; im alten Charakter liegen außerdem `EarnEXP` und `increase LV&Skill Point`. Heute existieren eigenständige Erfahrungs-, Wachstums- und Skillpunktregeln im Backend-Repository. | Alte Tabellenwerte nicht übernehmen. Alte Darstellungs-/Ereignisabläufe können Referenz sein; die aktuelle Kurve und Kostenstruktur bestimmen das neue Verhalten. |
| Inventar | Ordnerstruktur enthält `InventoryComponent`, Item-/Slot-Strukturen, Item-Klassen sowie getrennte Inventar-, Slot- und Tooltip-Widgets. | Noch nicht vollständig geprüft. Datenmodell, UI und autoritative Aktionen getrennt bewerten; Backend-Inventar hat bereits Charakter-ID, Item-/Creature-Referenzen, Mengen und Upgrade-/Level-Felder. |

Der Export-Hilfsprozess ist beim Laden von `InventoryComponent` mit `Assertion failed: OwningNode` abgebrochen. Direkt davor meldet der Blueprint-Compiler einen ungültigen Struktur-Array-Typ für `Inventory` und eine ungültige `QueryItem`-Klasse. Das sichtbare Editorfenster blieb offen. Log: `tmp/legacy-systems-export.log`. Damit wurden von der geplanten Exportliste nur die ersten zwei Pfade bearbeitet; die folgenden Widgets und Tabellen gelten ausdrücklich nicht als exportiert oder geprüft. Im Viewer fehlen außerdem verschiedene alte Referenzen. Das ist zunächst ein Lade-/Abhängigkeitsbefund und kein Nachweis, dass die ursprüngliche Inventarlogik grundsätzlich unbrauchbar war.

`MasterEQStatsComponent` löste beim Export auf `AllStatsComponent` auf; beide Textdateien sind identisch und benennen denselben tatsächlichen Assetpfad. Sie sind daher nicht als zwei unabhängig geprüfte Systeme zu zählen.

Nächster sinnvoller Schritt: die Abhängigkeiten der Inventar-Strukturen und Item-Klassen gezielt auflösen, ohne die fehlerhaft ladende Komponente erneut blind zu öffnen. Danach Slot-/Tooltip-Darstellung und Equip-Aktionen separat sichten. Die Stat-Aufteilung kann als Referenz dienen; Besitzerzuordnung, Netzwerkverhalten und die Verbindung zum aktuellen Regelwerk werden neu aufgebaut.

## Ergänzung: die vom Nutzer gezeigten Charakter-Widgets

Die letzten beiden geöffneten Asset-Tabs waren `Character_Stats` und `Character_W` unter `/Game/ThirdPerson/Maps/Widges/Character`. Beide wurden im alten Editor inhaltlich betrachtet. Ihre Graphen und zusätzlich `Character_W_text` wurden lesend unter `outputs/legacy-character-widgets/` gesichert. `export-results.json` bestätigt die drei tatsächlichen Assetpfade und erfolgreichen Exporte. Der Hilfsprozess endete wegen vorhandener alter Asset-/Compilerfehler mit Exitcode 1; alle drei Einzel-Exporte sind vorhanden. Es wurde nichts im alten Projekt gespeichert oder ins neue Projekt übernommen und kein Spiel gestartet.

Die frühere Einschätzung allein anhand der Stat-Komponente war unvollständig: **Ein Teil der Neuberechnung liegt im Widget selbst.**

| Asset | Tatsächliche Rolle und Verbindungen | Konsequenz für den neuen Aufbau |
| --- | --- | --- |
| `Character_Stats` | Großes Charakter-/Ausrüstungsfenster. `Construct` ermittelt den Character über Spielerindex 0, speichert `TPC`, bindet `AllStats` an den Dispatcher `AllStatsComponent.CalcCharacterStats_DP` und ruft die Aktualisierung auch direkt auf. | Der Änderungs-Dispatcher ist als Konzept brauchbar. Den Besitzer künftig aus dem zugehörigen lokalen Spieler/PlayerState beziehen; keine globale Spieler-0-Zuordnung. |
| `Character_Stats.AllStats` | Liest zunächst die vorberechneten Vitalitäts-/HP-/Verteidigungswerte und schreibt Text. Anschließend werden u. a. `SetStr`, `SetDex`, `SetAmb`, `SetPAttack`, `SetVic`, `SetInt`, `SetFaith`, `SetMAttack`, `SetWis`, `SetAgi`, `SetLuck` auf der Stat-Komponente aufgerufen und ihre Ergebnisse angezeigt. Es sind zustandsändernde Aufrufe, keine reinen Text-Bindungen. | Neuberechnung unabhängig von einem geöffneten Fenster auf dem Dedicated durchführen. Das Widget bekommt die fertigen Werte und aktualisiert seine Darstellung. Die alte Reihenfolge und Abhängigkeiten vor dem Neubau als Referenz behalten. |
| `Character_Stats`-Bedienung | `Char Stat Toggle`, `OnKeyDown_Char`, Schließen, Mauszeiger und Eingabemodus; `ArmorSlotActive` prüft Slot-Zugehörigkeiten. | Bedienung und geeignete Layoutteile können übernommen oder nachgebaut werden. Ausrüstungsänderungen später als geprüfte Spielaktionen anbinden; nicht aus bloßer Textaktualisierung heraus berechnen. |
| `Character_W` | Kompakte Anzeige für Name, Level, Skillpunkte, Klassenbild, HP, Mana und EXP. `Construct` setzt Anzeigewerte und ruft die Balken-Ereignisse auf. Für Level/Skillpunkte sind Funktions-Bindungen vorhanden. Daneben gibt es ältere Prozent-Getter. | Als HUD-Vorlage brauchbar; eine eindeutige numerische Datenquelle und Aktualisierung verwenden. Vorhandene Getter nicht automatisch als aktiv gebundene Funktionen behandeln. |
| `Character_W`-Balken | `Health_Bar`, `Mana_Bar`, `EXP_Bar` lesen Textwerte, wandeln sie Text → String → Zahl und berechnen den Anteil. `Health_Bar` ist im alten Widget sogar als Server-Ereignis markiert (`FunctionFlags=2097216`). | Zahlen direkt aus dem replizierten Zustand beziehen und Maximalwert 0 behandeln; erst für die Darstellung formatieren. Eine Server-Markierung auf einem normalen UserWidget ersetzt keine Netzwerkverbindung über einen replizierten Actor/Controller. Das neue HUD bleibt im Frontend. |
| `Character_W.EXP_Bar` | Im exportierten Eventgraph speisen `maxHealth_Text` und `currentMana_Text` den Prozentwert des EXP-Balkens. Für Health/Mana sind dagegen die jeweils passenden Textvariablen verbunden. Die daneben vorhandene EXP-Getter-Funktion ist laut exportierter Bindungsliste nicht an den Balken gebunden. | Konkreter Verdrahtungsfehler im geprüften Altstand: EXP aus aktueller Erfahrung und zugehörigem Schwellenwert beziehen. Statischer Graphbefund, kein durchgeführter Laufzeittest. Siehe `outputs/legacy-character-widgets/bar-sources.json`. |
| `Character_W_text` | Separate HP-/MP-/EXP-Textanzeige mit `prograssBars` und einer über `Delay 0.2` wiederholten Aktualisierung; liest Character, GameInstance und Stat-Komponente. | Nicht als zweiten parallelen Daten-/Pollingpfad übernehmen. Falls die Darstellung benötigt wird, dieselben Werte und Änderungsereignisse wie das übrige HUD verwenden. |

### Zusätzliche Wertequellen nicht vorzeitig verwerfen

In `AllStatsComponent` existieren neben Basis-/Levelwerten und passiven Skills die Beiträge `W_*` (Waffen), `A_*` (Rüstung), `J_*` (Schmuck), `S_*` (Soul) und `B_*` (Belt). Nicht für jedes Attribut sind alle Quellen gleich ausgeprägt. Das Charakterfenster enthält unter anderem:

- Kopf, Brust, Hände, Füße, Gürtel sowie Haupt-/Nebenhand;
- Amulett, zwei Ohrring- und zwei Ringslots;
- sechs separate `BeltSlot_01` bis `BeltSlot_06`;
- einen `Supporter_Slot`.

Das Vorhandensein dieser Variablen und Plätze belegt **keine fertig geplante oder implementierte neue Spielmechanik**. Insbesondere die genaue Bedeutung der Belt-/Soul-/Supporter-Beiträge muss mit dem Nutzer geklärt werden. Sie werden als offene Quellen aufgenommen und nicht stillschweigend als überflüssig gestrichen oder bereits umgesetzt behandelt.

Für den Neubau folgt daraus: Der Dedicated benötigt einen gemeinsamen Aufbau für Basiswerte und Beiträge verschiedener Quellen, statt nur Waffen/Rüstung/Skills fest einzubauen. Welche Beiträge flach, prozentual, temporär oder stapelbar sind und in welcher Reihenfolge sie wirken, ist vor der Umsetzung festzulegen. Noch nicht vorhandene Systeme können später Beiträge liefern; ihre Regeln werden durch diese Bestandsaufnahme nicht erfunden. Charakterfenster und HUD sollten denselben fertigen Zustand anzeigen, ohne ihn selbst erneut zu berechnen.
