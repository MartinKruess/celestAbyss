# Physische Nahkampfflächen

Stand 1. November 2026. Erster Durchgang: einzelne Einschläge, keine neuen Animationen.

| Skill | Bestätigte Fläche | Auswahl |
| --- | --- | --- |
| Abräumer 3 | Trapez nach vorne, 2,5 m lang, 1 m breit am Anfang / 1,5 m am Ende | Drei nächste Gegner |
| Energieentladung 35 | Kreis um Anwender, Radius 5 m | Alle gültigen Gegner |
| Rotier Schlag 87 | Kreis um Anwender, Radius 2 m | Alle gültigen Gegner |
| Schockwelle der Regeneration 98 | Kreis um Anwender, Durchmesser 5 m = Radius 2,5 m | Alle gültigen Gegner |
| Beben 15 | Kreis um Anwender, Durchmesser 3 m = Radius 1,5 m | Alle gültigen Gegner; bestehende Verlangsamung |
| Erdbrecher 39 | Kreis um Anwender, Durchmesser 5 m = Radius 2,5 m | Fünf nächste Gegner; Rückstoß 1 m, keine Bosse |
| Schmetterschlag 96 | Drei Stränge 4 m × 0,5 m bei 0° und ±25° | Drei nächste Gegner je Strang; ein voller Treffer je berührtem Strang |

Für den Butcher teilen sich Schmetterschlag #96 und Erdbeben #38 den
freigegebenen Zweihandaxt-Clip. Der Dedicated löst den vorhandenen Flächentreffer
bei Frame 49 von 60 fps aus. Schmetterschlag zeigt die drei aufreißenden Stränge.
Erdbeben zeigt drei zusammenhängende Staubfronten im bestehenden 5-m-Radius.
Beben #15 verwendet eine dieser Fronten im bestehenden Radius von 1,5 m.
Die Staubwellen sind rein visuell und verformen den
Levelboden nicht. Die Bewegung für die Gladiator-Linie mit zwei Einhandäxten
ist separat vorgesehen.

Der Dedicated Server erfasst die Empfänger einmal bei Castende. Jeder Empfänger
läuft getrennt durch die bestehende Treffer-, Ausweich-, Block-, Crit-, Rüstungs-,
Schadens- und Effektberechnung. Ein gemeinsamer PassiveActionId begrenzt
anwendungsbezogene Wirkungen auf eine Anwendung, statt sie je Gegner auszulösen.
Kosten und Cooldown starten einmal beim Einschlag, auch bei leerer Fläche.
Abbruch vor dem Einschlag oder unzureichende Ressourcen verursachen keine Kosten.
Eigene Lebenskosten und Opfergabe werden gemeinsam vor Zahlung geprüft; die
Summe darf den Anwender nicht töten. Gegnerkörper schirmen andere Empfänger nicht
ab; Weltgeometrie bleibt eine Sichtbarriere. Kreisreichweite verwendet die
vorhandene Zieloberflächenprüfung. Das Trapez prüft die projizierten Kollisions-
bounds der aktuellen Kreatur-Prototypen gegen die vier Flächenkanten (SAT).
Die drei nächsten Ziele werden anhand ihres Zieloberflächenabstands gewählt.

Schockwelle übernimmt die vorhandene Heilung aus tatsächlichem Lebensverlust
je Gegner. Die Summe entspricht der gespeicherten Heilquote des Gesamtschadens;
Verfehlen, vollständiger Block und Immunität heilen nicht. Animationen/VFX
bleiben ein eigener Darstellungsdurchgang; keine bestehenden Assets verändert.

Die drei zuvor offenen einfachen Geometrien sind bestätigt. Schmetterschlag
ersetzt den früheren Einzelzielanschluss in beiden zugeordneten Klassen. Ein
Gegner kann bis zu drei volle Treffer erhalten, wenn er mehrere Stränge berührt;
die Zwischenräume des Fächers sind keine Trefferfläche. Kosten und Cooldown
bleiben einmalig. Die gespeicherten Schadens-/Kostenkurven bleiben erhalten.

Rückstoß verwendet einen gemeinsamen serverseitigen, replizierten Bewegungsweg:
1 m über 0,2 Sekunden als technische Interpolation, Kollision und tragfähiger Boden
werden schrittweise geprüft. Die Monster-KI pausiert ihre eigene Bewegung bis zum
Ende. Fehlender Boden, Wandkontakt, Tod und Bossstatus beenden die Verschiebung.
Bosse sind grundsätzlich gegen jeden Rückstoß immun. Diese Regel steht auch in
den übrigen strukturierten Rückstoßdefinitionen 233 und 258; deren eigene noch
nicht angeschlossene Bewegungs-/Terrainabläufe bleiben separate Arbeit.

Sprungschlag 106 benötigt den Sprung-/Landungsablauf. Physische Mehrfachfolgen,
Wutkosten und anhaltende Gruppenfelder sind eigene Durchgänge.

Radiusrecherche zu Schockwelle: 317 JSON-Dateien einschließlich Historie mit
748 Skill-98-Datensätzen geprüft; kein früheres numerisches Flächenmaß gefunden.
Die Bestätigung von 5 m Durchmesser ersetzt diese Lücke ausdrücklich.

Verifiziert und installiert: 53 JavaScript-Tests sowie alle 28 nativen Gruppen
im Host und im lokalen Spielprojekt bestanden. 80 installierte Dateien per
SHA-256 geprüft, keine Abweichung; Backup und Manifest unter
`tmp/physical-area-installed.json` protokolliert.


## Felszähne 255 – Anschluss der vorwärts gerichteten Fläche

Bestätigt: Rechteck direkt vor dem Anwender, 4 m breit und etwa 5 m lang,
in Blickrichtung. Kein anvisiertes Ziel als Flächenzentrum. Ein Initialtreffer
je Gegner am Castende, keine Zielbegrenzung, kein DoT und kein Mehrfachschaden
durch die später sichtbaren drei oder vier Zähne. Bestehende physische Werte,
Mana, Cooldown und Weisheit-des-Salamanders-Modifikatoren bleiben erhalten.
Die vorhandene SAT-Flächenprüfung behandelt das Rechteck als Trapez mit zwei
gleich breiten Enden. Darstellung und sichtbare Zahnzahl folgen später.


## Schurken: Klingentornado 65 und Wirbelnde Klinge 126

Wirbelnde Klinge übernimmt ausdrücklich Variante B: einmaliger Rundumtreffer auf
alle Gegner in Radius 4 m, keine Vorwärtsbewegung und keine fünf Treffer.
Bestehender Skill-Grundschaden je Treffer 277 +35/Rang bleibt einmalig, inklusive
Charakterangriff; bestehende Mana-Kurve 346 +44/Rang bleibt unverändert.

Klingentornado verteilt **sechs Einzeltreffer insgesamt**, niemals sechs je Gegner.
Radius 5 m um die aktuelle Figur, maximal sechs verschiedene Gegner und drei
Angriffsversuche je Gegner. Unbesuchte gültige Gegner werden vor Wiederholungen
gewählt. Verteilungen: sechs Gegner je 1; fünf 2/1/1/1/1; vier 2/2/1/1; drei je 2;
zwei je 3; einer maximal 3. Nicht belegbare Plätze verfallen. Die Belegung wird
vor jedem Slot neu geprüft; nachträglich eintretende Gegner können übrige Slots
bekommen. Ein Treffer durchläuft die gemeinsame physische Einzelzielberechnung.
Trefferchance, Block und Crit gelten unverändert; ein verfehlter Versuch erzeugt
keinen Ersatzslot. Es gibt keinen alten 50-Prozent-Nebenzielabzug.

Bestätigtes Tempo: 4 / effektives Angriffstempo, begrenzt auf 1–4 Sekunden.
Angriffstempo umfasst die vorhandenen Angriffsverlangsamungen und wird beim
Start bestimmt. Sechs gleichmäßige Slots vom Castende bis zum Dauerende, also
bei Basistempo 0/0,8/1,6/2,4/3,2/4 Sekunden nach Castende. Kosten und Cooldown
einmal beim Start, auch wenn Slots später leer sind. Bewegung, Kontrolle,
Tod, Lebenwechsel oder Abbruch verhindern weitere Treffer. Bereits bezahlte
Kosten/CD bleiben bestehen. Mana 113 +41/Rang ist bewusst erhalten; die alte
OutputCost-Ableitung auf vier Treffer wurde durch diese explizite Kurve ersetzt,
damit die neue Trefferzahl die Kosten nicht still erhöht. Keine neuen Assets.


## Erdbeben 38 angeschlossen – 2026-11-01

Bestehende Definition unverändert übernommen: Schamane und Butcher, Kreis um den
Anwender mit 5 m Radius, ein Treffer pro gültigem Gegner, keine Zielbegrenzung.
P-Grundschaden 167 +53/Rang und M-Grundschaden 35 +25/Rang, jeweils einmal plus
passendem aktuellem Charakterangriff. Gemeinsame Treffer-/Crit-/Block-/Abwehrpipeline;
passende Schadensmodifikatoren getrennt je Kanal. Slow 7–16 % für 3 Sekunden nach
Treffer, Mana 51 +20/Rang einmalig, 0,1 s Cast und 55 s Cooldown. Kein Rückstoß.
MagicalBaseDamage bleibt ausdrücklich NotReplicated; kein neuer Client-Payload.
Datenbankmarker definiert, Backup vor Update; alle 261 IDs und Felder DB-identisch.

Build und 31 native Gruppen grün, 27 gezielte JS-Tests grün. Der native Test führt
den echten Rundumcast für beide Klassen aus und prüft beide Schadenskanäle gegen
Abwehr, Vorder-/Rückseite, Außenbereich, Slow, einmalige Zahlung und Doppelabschluss.
Alle 13 Klassenkataloge unter 48.000 Byte. 89 installierte Dateien hashidentisch.
Backend, Dedicated und Editor neu gestartet; Schurki normal beigetreten und im
Testlevel mit Werten und Toolbar sichtbar. Persönliche Sichtprüfung von Erdbeben
am betreffenden Charakter bleibt offen. Die AOE-Labels und korrigierten Kurztexte
sind beim Backend-Neustart ebenfalls ausgeliefert. Offene AOE-Liste: 23 statt 24.
Nachweise: `tmp/earthquake-proof.json`, `tmp/earthquake-build.log`,
`tmp/earthquake-native-tests.log`, `tmp/earthquake-install.log`.


## Blutiger Durchbruch 230 – Zweiphasenfolge installiert (2026-11-01)

Neue bestätigte Folge ersetzt Axtwurf und dreiphasigen Rundumabschluss: zuerst
höchstens ein Gegner bis 2 m vorne mit einem Drittel P-Skill-Grundschaden; dann
2 m geradeaus durch Kreaturenkörper, Blickrichtung bleibt; danach die drei
nächsten weiteren Gegner im vorderen Halbkreis (180 Grad, Radius 2 m) um die
neue Position mit je zwei Dritteln Grundschaden. Das erste Ziel wird nicht erneut
getroffen. Je Treffer voller aktueller P-Angriff, maximal vier verschiedene Ziele.
Grundschadenskurve 540–5400, Mana 216–2160, Cast 0,4 s und CD 90–81 s erhalten.

Der gespeicherte Abstand von einer Sekunde zwischen den ersten beiden alten
Phasen ist vorläufig die Bewegungsdauer; keine neue freigegebene Animation.
Root Motion benutzt den vorhandenen Dashweg. Weltkollision und tragfähiger Boden
werden geprüft; der Endpunkt muss frei sein. Nur Kreaturen werden während der
Passage ignoriert; bestehende Ignore-Einträge bleiben erhalten. Nach Abschluss,
Abbruch oder Lebenwechsel wird die temporäre Ausnahme entfernt. Zahlung/CD einmal
beim ersten Hieb, Doppelaufrufe erzeugen keine weiteren Treffer oder Zahlungen.
Folgeziele werden erst am Ende der tatsächlichen Bewegung erfasst.

32 native Gruppen und 28 gezielte JS-Tests grün. Neuer nativer Test führt echte
Root Motion durch das erste Monster aus (gemessene X-Verschiebung 200,02 cm),
prüft Drittel-/Zweidrittelschaden, Front-/Rückseite, nächste drei, Ausschluss des
ersten Ziels, Reichweite, Weltwand, leere Anfangsfläche, Kosten, Abbruch und
Lebenwechsel. Vollständige 13 Klassenkataloge unter dem Replikationsbudget.
Definition in MongoDB samt Backup aktualisiert; alle 261 Definitionen DB-identisch.
Getesteten Build installiert und Backend/Dedicated/Editor neu gestartet.

Der definierte Gewinn von fünf Wut bleibt ausdrücklich beim späteren
Sonderressourcenanschluss. Der Skill ist deshalb hinsichtlich Angriff/Bewegung
angeschlossen, nicht hinsichtlich dieses Wutgewinns. Persönlicher Sichttest am
Gladiator und endgültige Animation sind nicht behauptet. Tooltips unterscheiden
beide Schadensphasen, drei Folgeziele und vier verschiedene Gesamtziele.
Nachweise: tmp/breakthrough-native-tests.log, tmp/breakthrough-js-tests.log,
tmp/breakthrough-build-fixed.log, tmp/breakthrough-install.log.
