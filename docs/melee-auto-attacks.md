# Nahkampf Autoattacks

## Kampfeinstieg über die Skillleiste – 25. November 2026

Tab erfasst sichtbare Gegner bis 15 Meter. Ein gezielter Angriffsskill lässt die Figur bei Bedarf
in Reichweite laufen. Nach erfolgreicher Ausführung folgen am selben lebenden Gegner reguläre
Autoangriffe im Waffentempo. Die Erholung beträgt mindestens 0,5 Sekunden. Beim Kunai-Todesstoß
bleibt zusätzlich das Eingabefenster für weitere erlaubte Stöße frei. Eigene Bewegung, Abwahl
oder Rechtsklick beenden die Folgeangriffe. Der manuelle Einzelschlag liegt auf T.

## Räumliche Trefferprüfung – 22. November 2026

Der Dedicated prüft Autoattacks mit Kristallaxt, Abenteurer-Zweihandschwert
und Ritter-Einhandschwert entlang ihrer jeweiligen Waffenbahn. Um Axtkopf
oder Schwertklinge liegt eine orientierte Box mit 1 cm Zugabe pro Seite.
Schwertgriff, Parierstange und Ritterschild gehören beim normalen Hieb
nicht zur Trefferfläche. Der Schildstoß bleibt eine eigene Fähigkeit.

Nur das ausgewählte Ziel kann Schaden erhalten. Der erste gültige Kontakt
pro Schwung durchläuft die bestehende Treffer-, Block- und Kritberechnung.
Seit dem 26. November 2026 darf der Autoangriff bei 130 cm (Kristallaxt),
135 cm (Zweihandschwert), 110 cm (Ritterschwert) oder 80 cm (Schurkendolche)
beginnen. Beim automatischen Anlaufen beträgt der Puffer für Dolche 10 cm, für beide Schwerter und die Kristallaxt 30 cm. Gemessen wird von der Charaktermitte bis zur Zieloberfläche. Die Trefferfenster
sind auf die Schneidenbahnen der vorhandenen Clips abgestimmt.

Im Spieltest am 26. November starteten Tankis Autoangriffe auch beim Anlaufen
der Würfelkante zuverlässig. Für spätere Vergleiche gelten als grobe Richtwerte
ab Körpervorderseite 110 cm mit dem Einhandschwert und 135 cm mit dem
Zweihandschwert. Für die Zweihandaxt stehen je nach Waffenmodell 150 bis
200 cm zur Diskussion.

Einhandäxte, Dolche und beide Streitkolben verwenden die bisherige
Kontaktprüfung. Bogen und Armbrust verwenden beide die Projektilprüfung
entlang der Flugbahn. Der Kugelradius an der Spitze beträgt 0,6 cm plus
1 cm Zugabe.

Stand: 31. Oktober 2026. Ergänzung des vorhandenen Rechtsklick-Autoattack-Pfads
um Butcher, Abenteurer, Schamane, Druide, Ritter, Gladiator und Schurke.
Magie-Autoattacks und Jägerpfeile behalten ihre bisherigen Ausführungen.
Der Seelenjäger benötigt weiterhin einen eigenen Armbrustanschluss.

## Schaden und Rhythmus

Einzelwaffen liefern einen physischen Treffer pro Grundzyklus. Gladiator und
Schurke liefern je Zyklus zwei getrennte Treffer: Hauptangriff mit 100 Prozent,
Nebenangriff mit 90 Prozent des serverseitig berechneten physischen Angriffs.
Die beiden Treffer erhalten jeweils ihre eigene Treffer-/Ausweich-, Block-,
Crit- und Rüstungsberechnung. Sie kosten weder Mana noch einen Skillcooldown.

Das Grundtempo folgt der vorhandenen Angriffstempokurve aus
`CelestAttackSpeed.h`: 1,3 Zyklen pro Sekunde bei 100 Temposollpunkten,
höchstens zwei Zyklen pro Sekunde vor gegnerischen Verlangsamungen.
Doppelwaffen liefern damit 2,6 beziehungsweise höchstens vier einzelne
Schläge pro Sekunde. Der Tempostat wird nicht zusätzlich verdoppelt.

Der erste Kontakt liegt bei einem Viertel des Zyklus. Der zweite Kontakt
folgt einen halben Zyklus danach; bis zum ersten Kontakt des nächsten Zyklus
liegt wieder ein halber Zyklus. Beispiel bei Grundtempo: Kontakte nach etwa
0,192 und 0,577 Sekunden, nächster Hauptkontakt nach etwa 0,962 Sekunden.
Die konkrete Unterteilung ist ein zeitlich gleichmäßiger technischer Anschluss
für die spätere Waffenanimation, keine bereits visuell abgenommene Bewegung.
Verzögerte Serverframes erzeugen keinen sofortigen nachgeholten Doppeltreffer;
der zweite Schlag behält seinen eigenen positiven Abstand.

Der aktuelle Entwicklungscharakter besitzt noch keine echte handgetrennte
Ausrüstung. Der Pfad benutzt deshalb den aktuellen physischen Angriff mit
dem beauftragten 100/90-Verhältnis. Vorhandene Equipmentregeln zur zweiten
Waffe sind dadurch nicht neu umgesetzt; deren spätere Handbeiträge müssen
gezielt an diesen Pfad angeschlossen werden.

## Prüfung vor jedem Kontakt

Der Server prüft geladenen, lebenden Charakter, erlaubte Klasse, aktiven
Angriffszustand, Bewegung/Fallen, Kontrollzustände, laufende Skills,
Zielzustand, Sicht und höchstens zwei Meter Abstand bis zur Kollisionsoberfläche.
Schadenswerte, Handfolge und Timer werden nicht vom Client geliefert.

Bewegung, Skillstart, Stoppen, Zielwechsel, Tod, Abmelden oder Weltabbau
entfernen ausstehende Schläge. Ein Ziel, das zwischen beiden Kontakten
verschwindet, stirbt, außer Reichweite gerät oder durch ein Hindernis verdeckt
wird, erhält keinen zweiten Treffer. Betäubung verhindert die Schläge;
reine Zaubersperre oder Festhalten verbietet keinen stationären Waffenangriff.

Der Client läuft vor dem Aktivieren des Nahkampf-Toggles bis auf zwei Meter
Oberflächenabstand heran. Diese Autoattack-Reichweite ist getrennt von der
Zauberreichweite; ein Druidenzauber behält seine zehn Meter.

## Animationsanschluss

`MulticastMeleeWindup` überträgt Blickrichtung, Hand, Zeit bis zum Kontakt und
Zyklusdauer. `MeleeAutoAttackSwing` ist die Blueprint-Anschlussstelle für die
spätere Bewegungsfamilie. Die Autorität über den Treffer bleibt beim Server.
Noch keine passende Waffenmontage oder sichtbare Equipmentwaffe hinzugefügt;
vorhandene abgestimmte Skillbewegungen bleiben erhalten.

## Prüfung und Installation

Werkzeuge: `unreal/BuildFrontendApi.ps1`, `unreal/TestMeleeAutoAttack.ps1`,
`unreal/InstallMeleeAutoAttack.ps1`. Der neue Test prüft echte zeitversetzte
Treffer und die Abbruchfälle, zusätzlich laufen bestehende Kampf-/Jäger-/
Projektil-/Schild-/Ziel-/Wertetests. Testprotokoll:
`tmp/melee-auto-native.log`; Installationsnachweis mit Dateihashes und
Sicherungspfad: `tmp/melee-auto-installed.json`.

Build und elf native Testgruppen bestanden. Installation im geschlossenen
Zielprojekt mit Sicherung unter
`E:/CelestAbyss_UE/CelestAbyss/Saved/MeleeAutoAttackBackup/20261031-151304-323`;
kopierte Dateien per Hash geprüft. Persönlicher Spiel-/Animationstest bleibt
offen. Kein Backendneustart oder gespeicherter Charakterfortschritt für die
isolierten Tests geändert.
Zusätzlich drei Testgruppen direkt im installierten Zielprojekt bestanden:
AutoAttack.Melee, AutoAttack.Timing und CombatRange.Surface
(`tmp/melee-auto-installed-test.log`).
