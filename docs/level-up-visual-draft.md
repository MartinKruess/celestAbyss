# Level-Up-Effekt: Arbeitsentwurf

Referenz: Nutzerbild `Magischer Levelaufstieg des Paladins.png` (31. Oktober 2026).
Gewünscht: detaillierter weißlich leuchtender Magiekreis am Boden, zwei
aufsteigende Lichtpunkte mit feinem Schleier, anschließend dünne senkrechte
Lichtlinien mit wechselnden Sparkles, zuletzt verzierte Cinzel-Schrift
`LEVEL UP` und aktuelle Stufe. Keine erzwungene Charakterpose.

Separate Editorvorschau: `unreal/PreviewLevelUp.py`, mit vorbereiteten
prozeduralen Grafiken aus `unreal/BuildLevelUpDraftGraphics.py` und
Phasenaufnahmen durch `unreal/ReviewLevelUp.py`. Assets ausschließlich unter
`/Game/Combat/LevelUp/Drafts`. Effekt insgesamt ca. 2,25 Sekunden plus Pause
in der Vorschauschleife. Vorhandene Heilungsentwürfe bleiben erhalten.

Noch nicht freigegebene Annäherung: Kreiszeichen und Ornamente sind
nachgezeichnete geometrische Platzhalter, keine exakte Kopie der Details.
Die angekündigte Detailansicht des Bodenkreises steht noch aus. Für die
Schrift wird die bereits verwendete Cinzel Regular verwendet; `25` ist im
Entwurf ein festes Beispiel auf einer temporären Textur. Die spätere
Spielanbindung muss die wirkliche Stufe dynamisch ausgeben und echten
Levelaufstieg von Login/Charakterladen unterscheiden. Noch keine
Gameplay-Anbindung, kein Build/Neustart/Install für diesen Entwurf.

Erste gemeinsame Verfeinerung: vier Hauptspitzen als gefüllte Pfeile, vier Zwischenornamente gefüllt, weicher Alpha-Glow des Kreises. Cinzel-Anzeige kleiner und näher am Kopf, seitlich auslaufende Linien, Kristallornament in der oberen Linie mit Seitenverzierungen. Lichtbahnen auf durchgehende kameragerichtete Streifen umgestellt (keine Zylinderkappen-Nähte), vier auseinandergezogene Filamente pro Lichtpunkt plus breitere Nebelschleier; Kugeln mit feinem Umlauf. Schrift bleibt vorläufig an der Figur; eine feste Bildschirmposition ist noch nicht entschieden. Vorversion gesichert unter tmp/level-up-draft-before-refinement.

Weitere Nutzerabstimmung: deutlich stärkerer Fantasy-Glow ausdrücklich erwünscht, auch als Richtung für zukünftige Magie-/Beschwörungseffekte. Level-Up-Entwurf jetzt 2,75 statt 2,25 s, Aufstieg 1,65 statt 1,28 s, Endhöhe 195 statt 224 cm. Kugeln/Schleier faden zwischen 1,72 und 2,22 s weich unter der Schrift aus. Bodenkreis endet 2,35 s; Schrift erscheint 1,05–1,36 s und bleibt bis zum Ausfaden 2,35–2,75 s. Zierlinien außen je ca. 5 Welteinheiten kürzer; Linie unter 25 unverändert. Stärkere Emission und weiche Glow-Höfe auch für Schrift.

Direkte Nutzerkorrektur: ausschließlich Schrift-Glow wieder zurückgenommen (Emission 5,5 statt 8; engere/schwächere Textur-Leuchthöfe). Kräftiger Kreis- und Bahnen-Glow bleibt erhalten.

Korrektur nach Nutzerfoto: Mehr Glow bedeutete nicht unscharfe/überstrahlte Glyphen. Scharfe Kreis- und Schriftmasken wiederhergestellt, Leuchthöfe auf getrennten Texturen/Materialien und separatem Actor unabhängig kontrolliert. Kontur-Emission auf 1,8 reduziert. Flacher, sanft bewegter Lichtnebel aus 18 transparenten Puffs separat wenige Zentimeter über dem Kreis. Referenzdeutung 'Lichtnebelschleier über scharfem Kreis' ist eine visuelle Vermutung, kein verifizierter Herstellungsprozess des Bildes. Fantasyleuchten bleibt gewünscht, Lesbarkeit und erkennbare Zeichen sind verbindlich.

Aktuelle Nutzerkorrektur: Cinzel SemiBold für LEVEL UP und Beispielstufe zum Vergleich. Schrift-Glow unverändert akzeptiert; zusätzlicher Kreis-Leuchthof abgeschaltet, Kreis-Kontur auf Emission 1,5. Flacher Lichtnebel bleibt eigenständig erhalten. Im Textur-Editor gibt es keinen Bold-Schalter, da diese Editorvorschau die Schrift rastert; finale Spielanbindung soll echte dynamische Font-Ausgabe nutzen.

Neuer Referenzkreis als eigene Assets ReferenceCircle/ReferenceCircleHalo: zeichnerische Annäherung an symmetrisches Nutzersiegel mit vielen konzentrischen Kreisen, variierenden Runen, vier runden Hauptzeichen und ornamentalen Speeren. Separate Erstellung unreal/BuildReferenceLevelUpCircle.py. Feine Details ohne flächige Weichzeichnung; selektive goldweiße Halo-Maske ausschließlich aus kräftigen Strukturen. Originalkreis in tmp/level-up-original-circle erhalten. Sphären starten bei ±98,215 cm exakt in den beiden gegenüberliegenden Rundzeichen (821/2048 der 245-cm-Texturbreite), Höhe 1,5 cm wie Kreis. Filamente laufen an ihren Köpfen zusammen. Zusätzliche kleine Glints steigen an Außen-/Mittelring und vereinzelt innen auf. Runen sind von Hand angenähert, keine pixelgenaue Extraktion; gemeinsame Sichtprüfung erforderlich.

Schrift auf Nutzerwunsch eine volle Sekunde länger gehalten: Ausfaden jetzt 3,35–3,75 s statt 2,35–2,75 s. Kreis und Lichtbahnen unverändert; Vorschauschleife 5,3 s.

Grundform nach neuer Referenz Okkulter Mandala mit Runenringen überarbeitet: vier kräftigere geschwungene Doppelstreben, stärkere Ringbänder, wechselnde durchgehende/unterbrochene/gepunktete Bahnen, gefülltes zentrales Viererkreuz und diagonale Spitzen. Kleine frei schwebende Karo-/Sternformen vollständig aus Bodenornament entfernt; solche Lichtfunken gehören in die separate Partikelanimation. Große integrierte Rundzeichen mit zentralem Viererzeichen bleiben als Sphären-Startpunkte unverändert. Vorversion unter tmp/level-up-reference-before-base-refinement gesichert. Näherung weiterhin nicht als exakte Kopie sämtlicher Runen freigegeben.

## Tagesabschluss – freigegebener visueller Stand
Nutzer akzeptiert die aktuelle überarbeitete Grundform samt Level-Up-Ablauf vorerst zur späteren Installation. Ursprüngliche Kreise ausdrücklich für andere Fähigkeiten behalten; Originaldateien und Vergleichssicherungen nicht löschen. Noch offen: Effekt bei jedem Level oder ausgewählten Stufen. Nutzer beendet die Arbeit für heute; keine weiteren Neustarts oder Installationen. Level-Up ist weiterhin Editorvorschau, noch keine echte Gameplay-Anbindung. Nächste Sitzung: Level-Up-Ereignis und dynamische neue Stufe anbinden, Wiederherstellungs-Port kompilieren/regressionsprüfen, gemeinsam einspielen. Freigegebene Heilungen sind bereits installiert; Wiederherstellungs-Port wartet weiter auf Build/Tests/Installation.

## Gameplay-Anbindung – Folgesitzung 31. Oktober

Verbindliche Nutzerentscheidung: Die große Variante erscheint erstmals beim
Aufstieg **14 → 15**, danach bei jedem weiteren Level. Eine kleine Variante
für die Aufstiege bis einschließlich Level 14 bleibt eine spätere Aufgabe.
Gelegentliche Quest-XP beschleunigen den Fortschritt zusätzlich; sie sind kein
permanenter Ertragsbonus. XP-Kurve und Monsterbelohnungen bleiben unverändert.
Die gespeicherte Oberweltreferenz erreicht Level 15 nach rund 5,9 Stunden;
diese Zeit enthält angenommene Wege und Pausen und ist keine reine Kampfzeit.

`ACelestLevelUpVisual` überträgt Kreis, zwei aufsteigende Lichter mit Filamenten,
Schleier, Glints und die abgestimmten Phasen ins Gameplay (Schrift bis 3,75 s).
Eigene Ornament-Assets unter `/Game/Combat/LevelUp/Runtime` enthalten keine
eingebackene Beispielzahl; LEVEL UP und erreichte Stufe werden als echte
Cinzel-SemiBold-Schrift ausgegeben. Akzeptierte Editorvorschau und ursprüngliche
Kreise bleiben erhalten; keine Charakterpose oder Bewegungssperre hinzugefügt.

Auslösung ausschließlich nach erfolgreichem serverseitigem `GrantExperience`,
owner-repliziert mit Empfänger, erreichter Stufe und Serverstartzeit. Laden,
Login, unveränderte Stufe und Levelverlust lösen nichts aus. Eine XP-Vergabe,
die mehrere Stufen überspringt, zeigt die erreichte Endstufe einmal an.
Das gilt gleichermaßen für Monster- und spätere Questvergaben über diese
serverseitige XP-Schnittstelle. Quest-Auszahlung wird hier nicht neu gebaut.

Prüf-/Installationswerkzeuge: `unreal/TestLevelUp.ps1`,
`unreal/ReviewLevelUpRuntime.py`, `unreal/InstallLevelUp.ps1`.
Technische Prüfung und persönliche Sichtfreigabe der dynamischen Schrift sind
getrennte Schritte; der Installationsnachweis steht in `tmp/level-up-installed.json`.

Build und fünf native Tests bestanden: Level-Up-Schwelle mit tatsächlicher
XP-Vergabe, Charakterwerte/XP, Heilungsausführung, Heilungseffekte und Inventar.
Gerenderte Laufzeitvorschau unter `tmp/level-up-runtime-review`: Kreis,
aufsteigende Lichter und dynamisches `LEVEL UP / 15` geprüft. Anfangs unsichtbare
Widget-Schrift durch fortlaufendes Rendern auch während ihrer Einblendpause
korrigiert. Persönliche Sichtfreigabe der neuen dynamischen Ausgabe bleibt offen.
Im geschlossenen Zielprojekt installiert; Dateihashes geprüft, Sicherung unter
`E:/CelestAbyss_UE/CelestAbyss/Saved/LevelUpBackup/20261031-113332-650`.
Zusätzlich besteht der Level-Up-Integrationstest direkt im installierten
Zielprojekt (`tmp/level-up-installed-test.log`). Kein Backendneustart und keine
Spieler-XP oder gespeicherten Charakterstände für diese Tests verändert.

