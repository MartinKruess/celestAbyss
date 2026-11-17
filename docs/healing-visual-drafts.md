# Heilungseffekte: zwei Empfängerprototypen

Stand 31.10.2026. Die unten beschriebene abgestimmte Nebel-/Kreuz-Familie
ist jetzt mit der Gameplay-Heilung verbunden und installiert. Die früheren
Lichtschleier-Entwürfe bleiben Vergleichsmaterial. Kein Montageclip des Empfängers
wird abgespielt, verändert oder gesperrt. Die Heiler-Zauberbewegung ist ein
anderer Arbeitsschritt. Der Entwurf ist keine gestalterische Freigabe.

## Kurze Heilung

0,78 Sekunden: kurzer Aufbau, inneres Aufleuchten im Körperbereich,
weicher zylindrischer Lichtschleier, kleine aufsteigende Funken und drei
dezente gebrochene Rautensymbole oberhalb des Kopfes. Kein Kreuz, keine
Blätter, keine Spiralbänder. Der Schleier wurde nach gerenderter Sichtprüfung
abgeschwächt; Funken erhielten ein eigenes Material.

Ein gemeinsamer Effekt hat drei Farbvarianten: Grün für Heilung,
helleres weißliches Grün für Göttliche Heilung, stärker weißlich schimmerndes
Grün für Kuss der Aurora. Farbkonturen und Plus-Heilzahlen sind weiterhin
ein separater UI-Arbeitsschritt.

## Wiederherstellung

Aufsteigende Lichtsegmente mit mehr Bewegung, sechs Prozent Restleuchten
zwischen den Pulsen (technisch 5,5 %). Etwa 0,8 Sekunden Aufbau vor dem Tick,
kurzer heller Abschnitt und etwa 0,9 Sekunden Ausblenden. Auf maximaler
Skillstufe Peaks bei Sekunde 3, 6, 9, 12 und 15; anschließend Ausblenden.
Der Zeitverlauf wird aus dem absoluten Effektalter berechnet, daher auch
pausierbar und für die Vorschau reproduzierbar.

## Dateien und Prüfung

- Native Geometrie und Zeitverlauf: `CelestHealingVisual.h/.cpp`.
- Materialien: `/Game/Combat/Healing/Drafts/M_HealingVeil` und `M_HealingSpark`;
  Erstellung durch `unreal/BuildHealingMaterials.py`.
- Unreal-Vorschau: `unreal/ReviewHealingEffects.py`; ausschließlich im
  isolierten Host. Erst kurze Heilung, danach Wiederherstellung. Mit
  `-CelestHealingLoop` läuft die Vorschau im Editor ohne Spielsession.
- Aufbereitung tatsächlicher Unreal-Renderbilder als GIF:
  `unreal/PackHealingPreview.py`. Ausgaben unter `tmp/healing-visuals-v3/`.
- 64 gerenderte Phasen-/Farb-/Ansichtsbilder; Hauptansicht, Seite und
  Draufsicht geprüft. Der Titel der Draufsicht überlagert einen Teil des
  Bildes; er gehört nur zur Vorschau, nicht zum Effekt.
- 20 native Testgruppen bestanden, darunter `Celest.Healing.Visuals` für
  kurze Effektdauer, langsamen Aufbau, Tick-Peaks, Restleuchten und Farbabstufung.
  Eine praktische Prüfung im laufenden Spiel ist noch ausstehend.

Effektstart und Tickzeiten kommen in der eingebundenen Fassung vom Server.
Die spätere Sichtbarkeit für Außenstehende bei unsichtbaren Empfängern muss
weiterhin die festgehaltene Gruppenregel berücksichtigen. Bis dahin wird
nur an den eigenen Controller repliziert. Der Effekt verändert keine Bewegung.

## Abgestimmte neue Heilungsrichtung

Der Nutzer bevorzugt die Kombination aus feinem grünem Partikelnebel,
kleinen Funken und ausgefüllten, aufsteigenden grünen Kreuzen. Die frühere
Kombination aus Lichtbahnen und gestrichelten Rautensymbolen bleibt als
Vergleich erhalten. Die neue Vorlage läuft direkt im isolierten Unreal-Editor
durch `unreal/PreviewHealingMist.py`; keine Änderungen an Charakterclips.
Eigene Materialien: `M_HealingFog_Draft` und `M_HealingCross_Draft`.

Diese Kombination ist nur für Heilung abgestimmt. Wiederherstellung wird
zurückgestellt und erhält später einen eigenen Entwurf. Die aktuelle
Vorschau zeigt ausschließlich wiederholte kurze Heilungen.

Abfolge relativ zum Effekteinsatz: Nebel beginnt sofort und baut
sich bis 0,10 Sekunden auf. Kreuze erscheinen bei 0,32–0,48 Sekunden. Nebel blendet
bei 0,55–0,80 aus, Funken bis 0,90. Kreuze bleiben etwas länger und blenden
bei 0,85–1,20 aus. Der Nebel ist damit ungefähr 0,8 Sekunden vorhanden;
die Kreuze verschwinden 0,4 Sekunden nach ihm.
Die Heilwirkung soll sofort mit dem Nebelbeginn eintreten, ohne auf
das Erscheinen oder Verschwinden der Kreuze zu warten. Die serverseitige Heilung erfolgt
weiterhin nach ihrer regulären Castzeit.

Die grüne Nebel-/Kreuz-Variante ist der normalen Heilung zugeordnet.
Göttliche Heilung übernimmt dieselbe Geometrie und Phasenfolge; nur Kreuze
und kleine Lichtpartikel erhalten einen dezenten weißlichen Glimmer mit
sichtbarem Grünstich. Der Nebel bleibt grün, die Emissionsstärke wird nicht
pauschal erhöht.

Kuss der Aurora (`style=2`) übernimmt die Kombination mit sanft goldweißen
Kreuzen, weißlicherem Nebel und weißen Lichtpartikeln. Die Ausblendphasen
liegen jeweils 0,2 Sekunden später: Nebel bis 1,00, Lichtfunken bis 1,10,
Kreuze bis 1,40 Sekunden. Der Start und die Heilwirkung bleiben unmittelbar;
die Verlängerung betrifft nur das kosmetische Nachleuchten. Heilung und
Göttliche Heilung behalten ihre bisherigen Farben und Zeiten.
Aktuelle Vorschau: Kuss der Aurora.

## Spielausführung und Einspielung

Zuordnung: Heilung (64) grün, Göttliche Heilung (78) weißgrüner Glimmer,
Kuss der Aurora (58) goldweiß mit weißlicherem Nebel und 0,2 Sekunden
längerem Ausklang. Erste Hilfe (41) und Lebensessenz (71) verwenden ebenfalls
die grüne Grundlage. Wiederherstellung (124) und das Aurafeld (108) behalten
ihre Heilfunktion, bekommen aber vorerst keinen dieser kurzen Effekte.

Jeder tatsächlich ausgeführte Heilimpuls startet den passenden Empfängereffekt,
einschließlich des zweiten Impulses der Göttlichen Heilung. Die Heilung wird
nicht vom kosmetischen Nachleuchten verzögert. Effektstart und Stil werden
vom Server nur an den eigenen Controller repliziert; so erfolgt bis zur
späteren Gruppensichtbarkeit keine Freigabe an Außenstehende. Der Client
berücksichtigt beim Effektalter die Serverzeit und folgt dem Empfänger.

20 native Testgruppen bestanden, inklusive echten Backend-Heilrängen,
Kosten, Cooldowns, Heilung bei vollem Leben, nachfolgenden Impulsen und
Eigentümer-Replikation. Am 31.10.2026 wurden 93 Dateien mit Sicherung im
eigentlichen Projekt installiert und per SHA-256 gegen den geprüften Stand
verifiziert. Backend und Dedicated Server sind aktualisiert. Die praktische
Clientprüfung der kombinierten Ausführung steht noch aus.

## Neuer Entwurf für Wiederherstellung

Separater Editor-Prototyp: `unreal/PreviewRecoveryHalo.py`.
Ein grüner, horizontaler Heiligenschein bleibt über dem Kopf während der
vollen Laufzeit sichtbar. Zu jedem Heiltick (maximal bei 3, 6, 9, 12, 15
Sekunden) beginnt 0,4 Sekunden vorher ein Sprühregen mit einer Sekunde Dauer
und endet 0,6 Sekunden nach dem Tick (nachträglich um je 0,2 Sekunden erweitert).
Die Partikel fallen von oberhalb des Kopfes abwärts. Die meisten enden
auf Oberarmhöhe, weniger an der Hüfte, nur einzelne knapp darunter.

Pro Puls erscheinen genau zwei ausgefüllte Pluszeichen: zuerst Hüfte
bildlinks und Kopf bildrechts, beim zweiten Puls umgekehrt; danach weiter
abwechselnd. Diese Seiten werden aus der aktuellen Kamera abgeleitet.
Es gibt keine neue Empfängerpose. Der Entwurf ist zunächst nur Vorschau,
keine Änderung am installierten Runtime-Effekt oder an Heilwerten.

Erste Verfeinerung: oberes Plus 18 cm abgesenkt, unteres Plus unverändert.
Der Reif folgt dem `head`-Knochen mit skaliertem Höhenabstand und ist nicht
mehr an einer festen Welthöhe befestigt. Mittelliniendurchmesser von 34 auf
28 cm reduziert; Querschnitt von etwa 0,6 auf 1,2 cm verdoppelt. Partikel
beginnen direkt an der Reifunterseite auf dessen Umfang, nicht darüber.
Die längere Fallzeit und leichte seitliche Drift ersetzen das schnelle,
gestreckte Abschießen. Die zwei Pluszeichen bleiben im bisherigen engeren
Zeitfenster um den Tick sichtbar. Vorversion mit Bildern liegt unter
`tmp/recovery-halo-before-refinement/` als wiederherstellbarer Vergleich.

Abstand nachfolgend präzisiert: etwa 8 cm freier Raum zwischen Reifunterseite
und sichtbarer Kopf-/Helmoberkante. Der Kopfknochen ist nur der bewegte Anker,
nicht die sichtbare Schädeloberseite. Beim aktuellen Mannequin wird die
Schädeloberkante mit ungefähr 17 cm über dem Kopfknochen angesetzt; diese
Schätzung ist keine universelle Rig-Konstante. Vorhandene Helmkomponenten
(`helmet`, `headgear`, `headarmor`, `helm_` im Komponentennamen) werden anhand
ihrer Bounds berücksichtigt. Bei der späteren Equipment-Anbindung müssen
separat angehängte Helme und andere Körper-/Kopfformen ebenfalls ihre echte
sichtbare Oberkante liefern. Nicht pauschal alle Kopfformen gleich hoch setzen.

Neuer Partikelentwurf: 40 statt 96 Partikel, etwas größere runde Nebelfunken. Fünf Höhenlagen erscheinen zeitlich von oben nach unten versetzt (12/10/8/6/4 Partikel). Jeder Funke sinkt weich nur 4–6 cm, statt vom Ring bis zur Hüfte zu schießen. Unterste Lage ungefähr Hüfthöhe; Pulsfenster bleibt -0,4/+0,6 Sekunden. Heiligenschein und wechselnde Plus-Symbole bleiben erhalten. Gestalterische Abnahme steht noch aus.

Partikelverteilung weiter aufgelockert: individuelle Höhenstreuung bis ca. ±10,5 cm, zufällige Winkel und Radien von 10–27 cm, individuell versetzte Startzeiten. Jeder fünfte Funke zusätzlich 9–18 cm hinter die Figur versetzt. Variation bleibt innerhalb eines Pulses stabil, damit nichts zittert. Sanftes Absinken erhalten; keine sichtbaren regelmäßigen Ringreihen beabsichtigt.

Nutzer hat den aufgelockerten Wiederherstellungsentwurf freigegeben. Native Anbindung für Skill 124 vorbereitet: ein Halo ab erfolgreichem Cast, rankabhängige Laufzeit aus letztem Heiltick, Pulse alle 3 Sekunden, owner-only replizierte Startzeit und Dauer, Erneuern ersetzt bisherigen Effekt. Bestehende kurze Heals unverändert. Kein Neustart beauftragt: Kompilierung, native Regression, Installation und Gameplay-Sichtprüfung stehen für die nächste gemeinsame Einspielrunde aus.
