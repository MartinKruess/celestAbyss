# Gebundener Schuss und Ausweichrolle – 02.11.2026

## Bestätigter Entwurf

Gebundener Schuss #53: zwei gleichzeitig fliegende Pfeile. Körperpfeil trägt den bisherigen Gesamtschaden, Bodenpfeil verursacht keinen weiteren Schaden. Der feste Bodenpunkt liegt beim Abschuss einen Meter vom Gegner zum Schützen. Vorhandene berechnete Trefferpunkte werden auf Sicht geprüft und der niedrigste gewählt. Das ist keine neue modellbezogene Socket-/Knochenliste; konkrete Körperteile später am jeweiligen Modell prüfen.

Nach beiden Treffern bremst die Leine ausschließlich den getroffenen Gegner innerhalb von 1,5 Metern horizontalem Radius. Small 40 %, Medium 20 %, Large und Bosse immun (Nutzerwahl für erste Spielprobe). Radius verlassen oder drei Sekunden seit Aktivierung: Verbindung endgültig entfernen, kein Wiederaufleben beim Zurücklaufen. Ziel-/Quelltod, zerstörte Pfeile und Lebenswechsel bereinigen die Verbindung. Mehrere Leinen addieren ihre Bremsung nicht, die stärkste aktive gilt. Keine Root-Wirkung, keine Befreiungsangriffe, keine Rolle und keine zusätzliche Angriffssperre nach dem Schuss. Kettenschuss bleibt unverändert.

Die Größenklasse wird ausdrücklich je Kreatur über TetherSize festgelegt; Standard ist Small. Sie wird nicht aus der Meshhöhe geraten. Bossstatus ist zusätzlich unabhängig davon immun. Spätere Kreaturen benötigen ihre passende Zuordnung.

Ausweichrolle #14: Stand To Roll als bereits vorhandener In-place-Ableger. WASD wird beim Aktivieren kamerarelativ abgetastet (auch diagonal). Ohne Eingabe Bewegungsrichtung, im Stand Blickrichtung der Figur. Der Dedicated prüft Zustand, Kosten und Bewegungsweg und genehmigt das Ziel. Vorläufig zwei Meter in der vorhandenen Dauer von einer Sekunde, Animation passend abgespielt. Bestehende Ausdauerkosten und Cooldowns erhalten; keine Unverwundbarkeit ergänzt. #21 Dash bleibt eigener Skill.

## Technische Grenzen und Prüfnachweise

Kreisprüfung und Verlangsamung laufen auf dem Dedicated. Die fünf Leinenparameter in FCelestProjectileRank sind NotReplicated; Clients erhalten nur die beiden Pfeilreferenzen und den aktiven Zustand für die Seildarstellung. Die vorhandene Reflection-Prüfung kontrolliert weiterhin die gesamte Struct-Feldliste.

Prüfstand: frischer Build erfolgreich; zwölf gezielte JavaScript-Tests und alle acht nativen Gruppen aus unreal/TestGroundTether.ps1 bestanden (einschließlich Replikationsvertrag und aller 13 Klassenkataloge). Protokolle: tmp/tether-focused-js.log, tmp/ground-tether-native.log. Der zusätzliche ältere Test in tests/targetDebuffs.test.js erwartet noch leere bereits implementierte Flächenskill-Definitionen und schlägt unabhängig hiervon fehl; nicht umgeschrieben.

Normaler Dedicated-Beitritt mit Jürgen, Level 66, geladenen Werten, 32 Skills und sichtbarem HUD am 02.11.2026 bestätigt. Im Live-Test über Taste 9: Körperpfeil 302,2 Schaden und Bodenpfeil 0 Schaden im selben Frame; einmalige Kosten und Cooldown, keine Rolle. Client-Beobachtung: eine Leine mit zwölf Segmenten nach 0,91 Sekunden, keine mehr nach 4,22 Sekunden. Der Live-Gegner war ein stationärer Testkörper: Bremsgefühl an laufenden Monstern und die endgültige Seiloptik bleiben gemeinsam zu beurteilen.

Ausweichrolle auf den zuvor freien Platz 6 gelegt und im Spiel ausgelöst; Stand-To-Roll wird abgespielt. Die Richtungsübergabe und Drehung sind nativ geprüft. Das automatisierte kurze A+6-Tastensignal belegt keine zuverlässig gehaltene Richtungseingabe; manueller WASD-Test bleibt offen. Tempo und Bodenanschluss brauchen die gemeinsame gestalterische Sichtprüfung. Der normale stehende Schuss wurde zuvor vom Nutzer positiv beurteilt und bleibt erhalten.


## Korrektur nach Spielprobe: Originalrolle

Der Nutzer hat die Beine der eingebundenen Rolle ausdr�cklich abgelehnt. Der bisherige Teststand war der alte In-place-Ableger auf eine Sekunde mit zwei Metern Kapselweg; keine gestalterische Abnahme. Neue ausdr�ckliche Vorgabe: Original A_Mixamo_Stand_To_Roll ohne K�rzung, Beschleunigung oder Distanzvorgabe. Die Datei wird unver�ndert aus dem verbindlichen Kandidatenbestand �bernommen (SHA256 8EB226B061B64ADD824E19BA5716AB1B4312B8C35C206421969BB74789D65F01).

Die Gameplayanbindung liest L�nge und horizontale Root-Bahn direkt aus diesem Original. Ein eigener replizierter RootMotionSource bewegt die Kapsel auf der Autorenbahn; �bertragen werden hierf�r nur Start und Ausrichtung. Der visuelle Single-Node-Player zeigt den vollst�ndigen Originalclip ohne AnimBP-/Postprocess-�berlagerung. Dieselbe bereits von der Kapsel ausgef�hrte horizontale Bewegung wird am Mesh ausgeglichen; H�he, K�rperrotation und s�mtliche Bonekeys bleiben aus dem Original. Danach wird die vorherige Animationsklasse restauriert. Kollisions- und Bodenpr�fung, Ausdauerkosten und Cooldown bleiben wirksam. Rund 2,37 Sekunden und 4,28 Meter sind gemessene Tooltipwerte, keine Ausf�hrungsgrenzen.

F12 erh�lt einen R�ckweg zum echten PlayerStart, wenn Login/R�ckkehrpunkt beide auf der Schadenszahlenplattform liegen. Die Monster-/NPC-Fl�che und die separate Testplattform geh�ren im aktuellen Dedicated tats�chlich beide zu Lvl_ThirdPerson.

Pr�fstand der Korrektur: Build erfolgreich (tmp/original-roll-build4.log), vier gezielte JavaScript-Tests und alle acht nativen Gruppen bestanden. Originaldauer und Viertelphasen-Rootbahn sind zus�tzlich gepr�ft. Mit Sicherung installiert (tmp/original-roll-installed.json), Original-UAsset bytegleich �bernommen. Regul�rer erneuter Dedicated-Beitritt mit J�rgen Level 66, 26 Werten, 32 Skills und sichtbarem HUD best�tigt. Nutzer steuert bereits selbst; automatisierte Eingabe wurde wegen paralleler Nutzereingabe zur�ckgewiesen. Deshalb sind Live-Sichtabnahme der neuen Rolle und F12-R�ckweg ausdr�cklich noch offen.

## Tempo-Spielprobe: Ausweichrolle #14 mit Faktor 2

Am 02.11.2026 beauftragt der Nutzer nach Öffnen von Stand To Roll ausdrücklich eine doppelt schnelle Ausführung im Charakter. Das ersetzt für diese Spielprobe die frühere Vorgabe zum Originaltempo. CelestOriginalRoll::PlayRate ist 2,0. Der Dedicated setzt Aktionsdauer und RootMotionSource auf halbe Cliplänge; die Rootbahn und die visuelle Pose werden mit doppelter Clipzeit abgetastet. Die vollständige Originalbahn und das UAsset bleiben erhalten (etwa 4,28 Meter in 1,18 Sekunden). Kosten, Cooldown und Skill #21 bleiben unverändert. Keine neuen replizierten Felder.

Build erfolgreich: tmp/double-roll-build.log. Alle acht nativen Gruppen aus TestGroundTether.ps1 bestanden (tmp/double-roll-tests.log und tmp/ground-tether-native.log), darunter Halbierung der Ausführungsdauer und die Original-Viertelphase in halber Zeit. Mit Sicherung im eigentlichen Spielprojekt installiert: tmp/double-roll-installed.json. Sichtabnahme des Tempos durch den Nutzer bleibt offen. Die bisherigen Backend-Tooltipmesswerte beschreiben noch das Originaltempo; für diese vorläufige Tempo-Spielprobe wurden die persistenten Skilldefinitionen nicht umgeschrieben.

Live-Nachweis dieses Teststands: normaler Dedicated-Beitritt über DevelopmentEntry (Login, Charakterauswahl, Ticket und Admission) erfolgreich; Jürgen Level 66, 26 Werte, 32 Skills und HUD geladen. Ausweichrolle per Taste 6 im Spiel ausgelöst, Cooldown sichtbar und anschließend Rückkehr zur stehenden Figur. Das subjektive Rolltempo und manuelle Richtungsvarianten bleiben zur gemeinsamen Beurteilung offen.

## Standardbewegung 450 / schnelles Laufen 600

Am 02.11.2026 hat der Nutzer nach der zunächst gewünschten 525 ausdrücklich Standardtempo 450 festgelegt. Der tatsächlich vorherige native Basiswert war 240. Aktueller Stand: Running ? 600 : 450 vor dem bestehenden Bewegungsfaktor, Buffs und Debuffs. Die Geh-/Laufanimationsassets wurden nicht geändert; das doppelte Ausweichrollentempo bleibt erhalten. Kein neuer Replikations- oder Initialisierungszustand.

Build und vorhandene native Gruppen Celest.MovementBuff.Execution und Celest.Skills.BoundShot erfolgreich (tmp/standard-450-build.log, tmp/standard-450-native.log). Die Bewegungstests prüfen 450 plus Buffpunkte, weiterhin 600 plus dieselben Buffpunkte sowie Rückkehr auf 450 nach Buffablauf. Mit Sicherung installiert (tmp/standard-450-installed.json). Die zwischenzeitliche 525-Spielprobe ist ersetzt.

Live-Beitritt mit dem finalen Stand 450/600 bestätigt: Jürgen Level 66 nach normaler Admission im Dedicated geladen, Werte/32-Skillkatalog im Clientprotokoll vorhanden und HUD sichtbar. Manueller Vergleich des Bewegungsgefühls und der Rolle bleibt Nutzerprobe.

## Spielprobe: Einstieg ab Frame 2 und ruhigere Rollkamera

Am 02.11.2026 beauftragt: die ersten zwei Frames testhalber überspringen und die Kamera weiter dem Charakter folgen lassen, ohne kleine Rollausschläge unmittelbar weiterzugeben. Laufzeitvariante ohne Assetbearbeitung: StartSeconds=2/60, bestehende PlayRate=2; Ausführung etwa 1,167 Sekunden. Rootbewegung wird auf den neuen Startpunkt bezogen, damit der übersprungene Weg nicht als Startteleport erscheint. Meshpose und Dedicated-Kapselbewegung verwenden dieselbe Clipzeit. Das Original-UAsset bleibt bytegleich, SHA256 8EB226B061B64ADD824E19BA5716AB1B4312B8C35C206421969BB74789D65F01. Standardtempo bleibt 450, schnelles Laufen 600.

Kameraversuch nur am lokal gesteuerten Charakter: SpringArm während der Rolle an die Kapsel binden (Welttransform erhalten), Positionsdämpfung mit CameraLagSpeed 12 und maximal 60 cm Abstand. Blicksteuerung, Zoom und Kamerakollision bleiben in ihrem bestehenden Pfad. Nach Ende/Abbruch 0,35 Sekunden zum Angleichen; LagSpeed steigt dabei auf 300, danach werden ursprünglicher Parent/Socket/Relativtransform und ursprüngliche Lagparameter restauriert. Erneute Rolle während des Angleichens erhält die ursprünglichen gespeicherten Einstellungen. EndPlay räumt die Wiederherstellung auf. Keine neuen replizierten Felder. Technische Prüfung und Live-Spielprobe werden unten ergänzt; subjektive Abnahme steht noch aus.

Technischer Stand: Build erfolgreich (tmp/roll-entry-camera-build.log und tmp/roll-entry-camera-build-final.log). Celest.Skills.BoundShot, Celest.MovementBuff.Execution und Celest.Skills.Stealth erfolgreich (tmp/roll-entry-camera-native.log). Die erweiterte Rollprüfung deckt gekürzte Dauer, versetzten Rootbahnstart ohne Positionssprung, Kapselanker/Dämpfung der Kamera und Wiederherstellung von Attachment, Transform und Lagparametern ab. Installation mit Sicherung und SHA256-Vergleich der installierten Dateien erfolgt (tmp/roll-entry-camera-installed.json).

Live-Nachweis: normaler Dedicated-Beitritt erfolgreich, Jürgen Level 66 mit geladenen Werten, 32 Skills und sichtbarem HUD. Der Spieltest ist zur manuellen Vergleichsprobe geöffnet. Kameraruhe und Übergang aus laufender Bewegung sind noch nicht gestalterisch abgenommen; Einzelaufnahmen belegen den zeitlichen Kameraverlauf nicht.

## Vorläufig akzeptierter Arbeitsstand / nächster Feinschliff

Nutzerabnahme am 02.11.2026: der aktuelle Rollen- und Kamerastand ist etwas besser und für die erste funktionsfähige Fassung ausreichend. Zwei übersprungene Frames beheben den Übergang aus der Vorwärtsbewegung vermutlich noch nicht vollständig; aktuell keine weitere Kürzung beauftragt. Standardtempo 450 und schnelles Laufen 600 werden vorerst beibehalten. Unterschiede durch spätere Charaktergrößen sind bei der späteren Animationsabstimmung zu berücksichtigen.

Die gezielte zweite Runde zu Skill-, Charakter- und Kreaturenanimationen sowie erneutem Balancing folgt, sobald die grundlegenden Systeme laufen. Dort insbesondere Bremsmoment der Ausweichrolle, kantige Bewegungen und auffälliges Hüpfen prüfen. Monster später etwas schneller machen; heute keine Änderung ihres Tempos. Dieser Stand ist als Arbeitsfassung angenommen, nicht als abgeschlossene Animationspolitur.

## Nächste Leinen-Spielprobe: 3 Meter, 60/30 Prozent, 1,5 cm

Neue Nutzeranweisung am 02.11.2026 ersetzt für die Spielprobe 1,5 m / 40-20 durch Radius 3 m und Small 60 %, Medium 30 %. Large und Bosse bleiben immun, maximale Aktivzeit 3 Sekunden und Ankerabstand 1 m bleiben erhalten. Nur Skill #53 in der Entwicklungsdatenbank geändert, vorherige Definition gesichert (data/balancing/history/before-ground-tether-3m-1793623966409/53.json), Katalog und Tooltiptexte neu exportiert. Erneute Admission lädt die neuen Dedicated-Ausführungswerte.

Da die vorhandene dunkle Leine kaum sichtbar war, wurde auf ausdrücklichen Wunsch ausschließlich der Meshdurchmesser von 0,8 cm auf 1,5 cm erhöht (Engine-Zylinder 100 cm Durchmesser, XY-Skalierung 0,015). Material und zwölf Segmente bleiben erhalten. Build erfolgreich (tmp/ground-tether-15mm-build.log), vier gezielte JavaScript-Tests bestanden; native Gruppen Celest.Skills.BoundShot und Celest.Skills.Stealth bestanden (tmp/ground-tether-15mm-native.log). Die Grenzprüfung bestätigt Verlangsamung bei 2,99 m und endgültiges Lösen bei 3,01 m. Der Kameratest benötigt einen ausdrücklich lokalen Testcontroller; diese Fixtureinitialisierung wurde ergänzt, nachdem die isolierte Gruppenausführung zuvor davon abhängig war. Keine Änderung der Kameraausführung.

Mit Sicherung installiert (tmp/ground-tether-15mm-installed.json). Sichtbarkeit der dickeren Leine und Bremsgefühl am laufenden Gegner bleiben für die gemeinsame Spielprobe offen.

Nach Installation normaler Dedicated-Beitritt mit Jürgen Level 66 bestätigt: Werte geladen, 32 Skills und HUD vorhanden. Die manuelle Sichtprobe der Leine steht bereit.

## Spielprobe: Auto-Attack → Feuerpfeil synchronisieren

Nutzerbeobachtung vom 02.11.2026: Feuerpfeil startet während der Bogen nach dem Auto-Attack abgesenkt wird, erst danach springt der Bogen hoch. Befund: Feuerpfeil #51 hatte Castzeit 0; BowPresentation 3 (volle Fight-Pose) wurde erst beim Projektilstart gesetzt. Ladeeffekte anderer Schüsse folgten einem festen Punkt vor dem Charakter statt dem eingelegten Pfeil.

Teststand: Feuerpfeil-Castzeit in der Entwicklungsdatenbank auf 0,25 s (vor Castspeed-Modifikatoren) gesetzt und Tooltip aktualisiert, Definition zuvor gesichert unter data/balancing/history/before-fire-arrow-windup-1793625887861/51.json. Keine Änderung von Schaden, Kosten und Cooldown. Am Beginn eines Bogenschusses erhält die volle Fight-Pose sofort Vorrang vor der vorherigen Erholung; während des Casts bleibt sie aktiv und wird schneller eingeblendet. Beim Projektilstart übernimmt Präsentationszustand 4 die Erholung: Fight-Haltung zunächst erhalten, Sehne entspannen und kosmetischen eingelegten Pfeil sofort ausblenden. Bestehende Auto-Attack-Ausführung erhält ihre bisherige Präsentation. Referenzposen und Animationsassets bleiben unverändert. Keine zusätzlichen replizierten Felder; Zustand 4 verwendet das bestehende replizierte Präsentationsbyte.

Ladeeffekte der drei Referenzschüsse folgen jetzt dem Pfeilauflagepunkt am tatsächlich gehaltenen Prototypbogen und werden beim Abschuss/Abbruch zerstört statt einen zweiten Effekt vor dem Charakter nachleuchten zu lassen. Flug- und Treffereffekt bleiben am Projektil. Dies ist eine erste Synchronisierung vorhandener Posen, keine neue fertig ausgearbeitete Schussanimation mit AnimNotifies. Laufhaltung mit Bogen bleibt ein gesonderter offener Punkt.

Build erfolgreich (tmp/bow-release-sync-build-final.log); sechs gezielte JavaScript-Tests und fünf native Gruppen bestanden: Celest.Arrow.Execution, Celest.ArrowVisual.ReferenceStyles, Celest.Weapon.PrototypeBow, Celest.Skills.BoundShot, Celest.Skills.Stealth (tmp/bow-release-sync-native.log). Native Regression reproduziert die vorherige Absenkphase, prüft Pose vor Freigabe, keinen vorzeitigen Pfeil, Erholungszustand nach Freigabe und Ladegeometrie am eingelegten Pfeil. Mit Sicherung installiert (tmp/bow-release-sync-installed.json). Sichtabnahme des Übergangs im laufenden Spiel bleibt offen.

Normaler Dedicated-Beitritt nach Installation erfolgreich: Jürgen Level 66, Werte und 32 Skills geladen, HUD sichtbar. Manueller zeitlicher Vergleich Auto-Attack → Feuerpfeil steht bereit; noch keine gestalterische Abnahme des neuen Übergangs.

Visuelle Nutzerabnahme am 02.11.2026: Übergang Auto-Attack → Feuerpfeil im installierten Spielstand selbst getestet und ausdrücklich als „sieht sehr gut aus“ bestätigt. Die Vorbereitung von 0,25 Sekunden und die korrigierten Bogen-/Abschussphasen gelten damit für diesen Übergang als akzeptierter Arbeitsstand. Diese Abnahme betrifft nicht automatisch die Laufhaltung mit Bogen oder sämtliche anderen Bogenskills.
