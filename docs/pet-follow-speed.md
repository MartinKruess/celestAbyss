# Folge- und Kampftempo

Pets benutzen bei einem gültigen verfolgten Kampfziel weiterhin unverändert `300 × MovementSpeed` aus ihrer Definition. Nach der bestehenden Prüfung von Zielentfernung und Erreichbarkeit wechseln sie ohne Kampfziel in den Folgemodus. Dort bestimmt die tatsächliche horizontale Geschwindigkeit des Besitzers das Reisetempo; Rennen und Bewegungstempo-Buffs sind dadurch bereits enthalten.

Der Aufholbonus wächst stetig mit dem Abstand zum vorgesehenen Folgeplatz hinter/neben dem Besitzer. Es gibt keine Sprünge an festen Metergrenzen. Beschleunigung und Verzögerung werden geglättet; beim stehenden Besitzer sinkt das Tempo beim Ankommen. Der bestehende Folgeabstand bleibt erhalten. Wegsuche, Bodenprüfung, Hindernis-Sweeps und Teleport als Auffanglösung bleiben aktiv. Hohe Schritte werden weiterhin in höchstens 30 cm lange Kollisionsprüfungen zerlegt.

Die Berechnung läuft ausschließlich auf dem Dedicated. Es werden keine zusätzlichen Bewegungsdaten oder Ausführungsregeln repliziert; Clients erhalten weiterhin die tatsächliche Actorbewegung. Das neue Folgetempo gilt für Slimes und Wölfe. Ein Reittiersystem wird hier nicht hinzugefügt; ein höheres tatsächliches Besitzertempo wird bereits unterstützt.

Der lokale Slime-Bewegungshüpfer ist 30 statt 24 Modellzentimeter hoch. Seine Dauer sinkt bei höherer beobachteter Geschwindigkeit von 0,8 bis mindestens 0,42 Sekunden. Die Auswertung mittelt empfangene Positionsschritte, statt kurze Netzwerkschritte als hohe Einzelgeschwindigkeiten zu behandeln. Die neue Dauer wird beim Zykluswechsel übernommen. Anfang und Ende des Hüpflaufs liegen auf derselben Bodenhöhe. Angriffe, Fütterung, Hungerhinweise und Entwicklung behalten ihre vorhandenen Vorrangregeln.

Die native Petprüfung bewegt einen echten CompanionActor über einen kollidierenden Testboden bei 450, 600 und 900 cm/s Besitzertempo. Sie prüft begrenzten Abstand (unter 350 cm), ausbleibende Teleports, Ankunft ohne Pendeln und unverändertes Kampftempo trotz schnellerem Besitzer. Weitere Prüfungen decken Höhe, Bodenkontakt und die begrenzte Hüpffrequenz ab.

Geprüft am 18.11.2026: finaler Development-Build und `Celest.InventorySlice.Core` mit den neuen Bewegungsszenarien erfolgreich; zusätzlich alle 41 Combat-Reuse-Gruppen und 14 Frontendtests/29 isolierte HTTP-Anfragen erfolgreich. Eine im ersten Durchlauf gefundene Rundungsabweichung des Sinus am Hüpferende wurde durch exakte Nullpunkte und die doppelt genaue PI-Konstante korrigiert; die finale Wiederholung besteht.

Das passende Modul wurde gesichert und mit Hashvergleich im eigentlichen Spielprojekt installiert. Normaler Dedicated-Beitritt mit geladenem Pawn, 26 Werten, vollständigen 32 Skills, sichtbarem HUD und wiederhergestelltem Slimie wurde geprüft. Das Spiel bleibt für den Nutzer geöffnet. Die subjektive Sichtprüfung des neuen Bewegungshüpfers und des Folgegefühls im laufenden Spiel bleibt zur gemeinsamen Abstimmung offen. Hungerzeit, Futterfortschritt und Slime-Materialien wurden nicht verändert.

Bekannter, unveränderter Backend-Teststand vor dieser Arbeit: 763/765; bestehende Fehler bei Butcher-Skill 14 in `skillTree.test.js` und Schmetterschlag in `timedDamageSimulation.test.js`.
