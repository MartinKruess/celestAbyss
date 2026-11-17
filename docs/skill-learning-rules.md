# Lernregeln im Skillbaum

Verbindlicher Stand vom 31. Oktober 2026. Bestehende Klassenverbindungen,
erste Charakterlevel, Klassenranglimits und Skillpunktkosten bleiben erhalten.
Die bisher unterschiedlich festgelegten Vorgängerränge werden durch die
gemeinsame Viertel-/Hälfteregel ersetzt. Die Regel wird auf die tatsächlich
für diese Klasse lernbare Maximalstufe angewendet.

## Erstes Lernen

Der oberste Rassenskill hat keinen Vorgänger. Er ist innerhalb seines Ranglimits
mit genügend SP ausbaubar, ohne zusätzliche Charakterlevel je späterem Rang.
Ein gelernter Rang im Rassenskill öffnet die unmittelbar folgende Reihe;
deren vorhandenes erstes Charakterlevel bleibt zusätzlich erforderlich.

Bei allen weiteren Verbindungen muss der Vorgänger mindestens ein Viertel
seines Klassenranglimits erreicht haben. Bruchteile werden aufgerundet.
Bei mehreren Vorgängern müssen alle ihre jeweilige Schwelle erfüllen.

| Maximalrang des Vorgängers | Erstes Lernen des Nachfolgers | Vollständiger Ausbau des Nachfolgers |
| ---: | ---: | ---: |
| 1 | 1 | 1 |
| 2 | 1 | 1 |
| 3 | 1 | 2 |
| 5 | 2 | 3 |
| 6 | 2 | 3 |
| 10 | 3 | 5 |
| 15 | 4 | 8 |
| 20 | 5 | 10 |

Die Sonderregel für direkte Nachfolger des Rassenskills ersetzt in der mittleren
Spalte die Viertelschwelle durch Rang 1. Ihre spätere Hälfteschwelle bleibt erhalten.

## Weiterer Ausbau

Ein mehrstufiger Nachfolger darf zunächst höchstens bis zur Hälfte seiner
eigenen Maximalstufe ausgebaut werden. Bei ungerader Maximalstufe wird diese
untere Hälfte abgerundet, damit sie nicht überschritten wird. Für den nächsten
Rang darüber müssen alle Vorgänger mindestens die Hälfte ihres jeweiligen
Klassenranglimits erreicht haben, diesmal aufgerundet. Danach ist der Ausbau
bis zum eigenen Maximalrang frei, soweit Level, Kosten und weitere vorhandene
Voraussetzungen erfüllt sind. Vorgänger müssen dafür nicht auf Maximum steigen.

Ein einstufiger Nachfolger ist unteilbar und darf bei erfüllter erster
Freischaltschwelle vollständig gelernt werden. Ein einstufiger Vorgänger muss
für sämtliche Nachfolger selbstverständlich seinen einzigen Rang gelernt haben.

Beispiele:

- Rassenskill 1/20 erlaubt Waffentraining bis einschließlich 10/20.
  Waffentraining 5/20 und der entsprechende Charakterlevel erlauben den ersten
  Angriff. Der Einstieg verlangt keinen Rassenskill auf Rang 10.
- Waffentraining 11/20 verlangt Rassenskill 10/20.
- Ein Angriff mit maximal zehn Rängen benötigt bei einem 20-stufigen Vorgänger
  zuerst dessen Rang 5. Angriffsrang 6 benötigt dann Vorgängerrang 10.
- Ein fünfstufiger Nachfolger darf bei erfüllter Viertelschwelle zunächst bis
  Rang 2; Rang 3 verlangt die Hälfteschwelle des Vorgängers.

## Voraussetzungen in der Beschreibung

Tooltip und Detailansicht nennen ausdrücklich die Voraussetzungen für den
nächsten Lernrang, beispielsweise „Voraussetzungen für Stufe 6“. Angezeigt werden
das bestehende erste Charakterlevel, die jetzt tatsächlich nötigen Vorgängerränge
und die SP-Kosten genau dieses nächsten Rangs. Fehlende Bedingungen sind rot,
erfüllte grün markiert. Beim Schritt in die obere Hälfte steigt die angezeigte
Vorgängerschwelle automatisch. Fehlende Vorgänger können das Lernen nicht umgehen.

Die gleiche native Funktion bestimmt die Tooltipanforderung, die Freigabe des
Lernknopfs und die serverseitige Annahme einer Lernanfrage. Genügend Punkte
ersetzen weder das Charakterlevel noch einen fehlenden Vorgängerrang.

## Bestehende Charaktere und Budget

Bereits gelernte Ränge, Belegungen und Punkte werden nicht zurückgesetzt.
Weitere Käufe müssen die neue Regel erfüllen. Bestehende Skills bleiben sichtbar;
Questfreigaben für höhere Baumabschnitte ändern sich nicht.

Der übliche erste Angriff bleibt auf Charakterlevel 6 erreichbar: Rassenskill
Rang 1 kostet 1 SP, Waffentraining bis Rang 5 zusammen 19 SP, erster Angriff
Rang 1 normalerweise 12 SP, insgesamt 32 SP. Beim Abenteurer sind es 30 SP.
30 Level-SP plus die geplanten acht Einstiegsquest-SP ergeben 38 SP. Diese
Lernregel implementiert oder vergibt keine Questbelohnungen.

Bestätigter Questplan als Grundlage dieses Budgets: „Kräuter sammeln“ gibt
2 XP, 5 SP und 100 Gold; „Der Handtuchdieb“ gibt für den Questabschluss 5 XP,
3 SP und 50 Gold, zusätzlich zum getrennten Kill-Ertrag des Wolfsjungen.
„Vergiss deine Waffe nicht“ gibt 5 XP, „Komm bald wieder“ 12 XP, jeweils ohne SP.
Die vier Questabschlüsse bringen zusammen 24 XP und acht SP. Die tatsächliche
Questimplementierung und Monsterbelohnung sind davon getrennt.

Die historischen `furtherSkillLevelsStatus: pending`-Marker im Katalog sind
keine zusätzlichen Sperren je späterem Charakterlevel. Die jetzt entschiedene
allgemeine Ausbauprüfung wird als `prerequisitePolicyVersion: 2` im Laufzeitkatalog
transportiert; konkrete Charakterlevel je weiterem Rang werden nicht erfunden.

## Technischer Anschluss

Backend: `services/skillTree.js` normalisiert die bisherigen Verbindungskanten;
`services/characterSkills.js` exportiert die klassenbezogenen Anforderungen.
Der native Vertrag in `CelestPlayProtocol.cpp` übernimmt Policy 2.
`FCelestSkillSummary::RequiredRank` berechnet die Anforderung anhand des nächsten
Rangs und des Elternlimits. `PrerequisitesMet` wird von Oberfläche und Server
gemeinsam verwendet. Alte isolierte Testverträge ohne Policy 2 behalten ihre
expliziten früheren Anforderungen.

Prüfwerkzeuge: `scripts/buildSkillLearningFixtures.js`,
`unreal/TestSkillLearning.ps1`, `unreal/InstallSkillLearning.ps1`.
Backend und Plugin gemeinsam übernehmen; neu eingelassene Charaktere erhalten
den neuen Katalog. Laufende Sitzungen mit bereits geladenem altem Katalog
benötigen reguläres Speichern/Verlassen und erneuten Eintritt nach Übernahme.

Prüfstand: 52 gezielte Backendtests und sechs native Testgruppen bestanden.
Die installierte Fassung im Zielprojekt besteht zusätzlich Lernregeln,
Skilltooltip und PlayContract. Sicherung vor Übernahme:
`E:/CelestAbyss_UE/CelestAbyss/Saved/SkillLearningBackup/20261031-161754-989`.
Dateihashes stehen in `tmp/skill-learning-installed.json`; persönliche Sicht-
und Spielabnahme bleibt offen. Ein überholter PlayContract-Test zur früheren
Skillnummer-Sperre wurde an den bereits bestehenden authentifizierten
Rangtransport angepasst; die Laufzeitfreigabe wurde dafür nicht erweitert.
