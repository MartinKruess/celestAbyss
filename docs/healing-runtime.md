# Heilung und Wiederherstellung – erste Ausführung

Stand: 30.10.2026. Zunächst werden die folgenden Skills auf den Anwender
ausgeführt. Ein ausgewähltes gegnerisches Ziel bleibt dabei ausgewählt und
erhält weder Heilung noch Schaden. Animationen und Zaubereffekte werden
gemeinsam abgestimmt. Die freigegebene Nebel-/Kreuz-Familie ist mit der
Gameplay-Heilung verbunden und im eigentlichen Unreal-Projekt installiert;
siehe [healing-visual-drafts.md](healing-visual-drafts.md).

| Nummer | Skill | Ausführung auf maximal gelernter Stufe |
| --- | --- | --- |
| 41 | Erste Hilfe | 275 HP nach 0,2 Sekunden |
| 64 | Heilung | 1540 HP nach 0,1 Sekunden |
| 58 | Kuss der Aurora | 2700 HP plus 5 % Max-HP in derselben Anwendung nach 0,6 Sekunden |
| 71 | Lebensessenz | 5 % Max-HP nach 0,3 Sekunden |
| 78 | Göttliche Heilung | 1035 HP nach 0,2 Sekunden, weitere 517,5 HP eine Sekunde später |
| 124 | Wiederherstellung | Fünfmal 600 HP bei Sekunde 3, 6, 9, 12 und 15 nach dem Cast; maximal 1050 Mana |
| 108 | Strahlendes Aurafeld | Sechsmal 100 HP bei Sekunde 1, 3, 5, 7, 9, 11; Bewegung erlaubt |

Die Rangwerte werden aus strukturierten Skilldaten aufgelöst, nicht aus
Beschreibungstexten. Mana und Cooldown werden erst bei erfolgreichem Abschluss
bezahlt bzw. gestartet. Bewegung unterbricht eine laufende Castzeit kostenlos.
Der Server prüft Mana, Leben, Debuffs und gelernten Rang erneut. Heilung umgeht
Trefferwurf, Rüstung und Crit; sie skaliert nicht zusätzlich mit Angriff.
Überheilung wird auf Max-HP begrenzt. Nachfolgende Impulse bestehen nach Ende
der Castzeit unabhängig von Bewegung fort. Tod, Logout und das Entfernen des
Charakters beenden ausstehende Heilungen. Dieselbe laufende Heilung wird bei
erneuter Ausführung ersetzt, nicht zusätzlich gestapelt. Ein eigener Angriff
oder eine andere aktive Heilung beendet die verbleibenden Aura-Impulse.

## Spätere Empfänger und Sonderregeln

- Gruppenheilungen benötigen Empfängersuche, Gruppenzugehörigkeit und Radiusprüfung.
- Himmlische Aufopferung (207) schließt den Anwender ausdrücklich aus und bleibt
  bis zur Gruppenunterstützung gesperrt; keine Umdeutung zur Selbstheilung.
- Kreaturenheilung/Lebenstransfer brauchen einen eigenen Begleiter.
- Wiederbelebung bleibt eine getrennte Anwendung auf ein totes verbündetes Ziel.
- Ätherregen, Stoßgebet, Entzugspfeil, Seelenernte und andere offensive Heilungen
  behalten ihre eigenen Treffer-, Feld-, Ressourcen- oder Kombinationsbedingungen.
- Unsichtbare Gruppenmitglieder sollen für ihre Gruppe sichtbar und gezielt
  heilbar bleiben. Für Außenstehende dürfen Heilung und Heileffekte die Position
  des unsichtbaren Empfängers nicht offenbaren. Diese Sichtbarkeitsregel muss
  auch die spätere Effekt-Replikation und Empfängerauswahl berücksichtigen.

Die Ausführung wurde im isolierten Unreal-Projekt geprüft und am 31.10.2026
mit Sicherung ins eigentliche Projekt installiert. Backend und Dedicated
Server wurden aktualisiert; die praktische Clientprüfung folgt beim nächsten
Spielstart. Dies ersetzt keinen manuellen Mehrspieler-Test.

## Effektvorgaben aus den Bildreferenzen

Der Empfänger erhält keine neue Pose und keinen Animations- oder Bewegungszwang.
Er darf weiter kämpfen und laufen. Die Zauberbewegung des Heilers wird separat
entworfen. Kurzheilung: etwa 0,6–0,8 Sekunden transparenter Lichtzylinder,
inneres Aufleuchten, wenige Funken und dezente Symbolik oben; kein Kreuz,
keine Blätter und keine dominanten Spiralbänder. Heilung bleibt grün,
Göttliche Heilung wird heller und weißlicher, Kuss der Aurora noch stärker
weißlich schimmernd; ein Grünstich bleibt immer erhalten.

Wiederherstellung: bewegte, aufsteigende grüne Energie; pulsierend passend
zu den tatsächlichen Heilticks. Zwischen den Pulsen darf der Effekt fast
verschwinden, aber ein schwaches Minimum bleibt. Bei längerem Tickabstand
können etwa 0,8 Sekunden Leuchten, weiches Aus-/Einblenden und eine kurze
Minimumphase verwendet werden. Bestätigte Laufzeitstaffel: 3 Sekunden ab
Stufe 1, 6 ab Stufe 5, 9 ab Stufe 10, 12 ab Stufe 15, 15 auf Stufe 20.
Alle Heilticks erfolgen im Abstand von drei Sekunden, erstmals nach drei
Sekunden. Die bestehende Manakostenregel (35 % der Gesamtheilung) bleibt
erhalten; Heilwert je Tick, Castzeit und Cooldown ändern sich nicht.

Heilzahlen sollen pro Anwendung/Heiltick einheitlich platziert mit Pluszeichen
erscheinen. Heller Ziffernkern mit farbiger Kontur ist für die spätere UI-Runde
vorgemerkt. Die Referenzbilder bestimmen nicht die Pose des Empfängers.

## Nutzung bei vollen Ressourcen

Heilungen und HP-/MP-Tränke dürfen auch bei vollen Ressourcen verwendet werden.
Kosten, Verbrauch und Cooldown gelten trotzdem. Überschüsse werden verworfen;
es gibt keine Überheilung. Wiederherstellung darf vor einem Kampf auf volles
Leben angewendet werden und heilt bei späteren Ticks entstandenen Schaden.
