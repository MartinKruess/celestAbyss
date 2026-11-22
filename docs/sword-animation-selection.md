# SwordAnimations – Auswahl

Das Quellpaket liegt unter `E:/CelestAbyss_UE/AssetArchive/SwordAnimations`.
Dort sind auch die 15 Rohkandidaten und die beiden Retargeting-Sätze an ihren
ursprünglichen Content-Pfaden gesichert. Inspect, Hit und Idle aus diesem Pack
haben keine Laufzeitzuordnung. Die folgende Liste dokumentiert die frühere
Auswahl.

- Attack: AS_Attack11 für Schattendolch (Skill #90). AS_Attack15 für Dolch, AS_Attack16 für mehrere Zweihandwaffen. AS_Attack23 und AS_Attack21 bleiben Einhand-Kandidaten. AS_Attack9 hat einen stärkeren Rückzug und wurde für den Durchstoß verworfen.
- Inspect: AS_Inspect1 und AS_Inspect2 für Objekte, AS_Inspect9 als Kandidat für Waffen.
- Unsheathe: AS_Unsheathe3 für Ritter, AS_Unsheathe12 für Schurke, AS_Unsheathe16 für Abenteurer, AS_Unsheathe18 für Bogen und Armbrust (Zweihandaxt optional), AS_Unsheathe20 für Einhandaxt und kleinen Streitkolben. Große Streitkolben können die Ziehbewegung einer Zweihandwaffe teilen.
- Idle: AS_Idle5 und AS_Idle6, Klassen noch offen.


Die Ziehclips für Ritter, Schurke, Abenteurer und Fernkampf liegen unter
`/Game/Combat/Animations/WeaponDraw` auf dem Spielskelett. Für das Wegstecken
spielt die Laufzeit diese Clips rückwärts. Der Zerstörer teilt sich die Bewegung
mit dem Abenteurer. `A_Draw_OneHandAxeMace` ist eine vorbereitete Kopie.
`AS_Attack16` ist die Vorlage für den Kreuzhieb von Brecher des Lichts (#20).
Im Spiel ist `A_RogueSkill_020_Game` unter `/Game/Combat/Animations/Rogue/Skills`
gebunden.

## Schurke – fest ausgewählte Angriffsclips

| Skill | Clip | Ablauf für die spätere Spielanbindung |
| --- | --- | --- |
| #17 Blutklinge | AS_Attack21 | Ein Treffer; die angestrengte Rückziehbewegung stellt den Lebensentzug dar. |
| #20 Brecher des Lichts | AS_Attack16 | Zwei schnelle Treffer. Die zwei Trefferzeitpunkte beim Kreuzhieb separat abstimmen. |
| #27 Dunkler Schlag | AS_Attack11 | Ein unmittelbarer Treffer. Teilt den Clip mit Schattendolch. |
| #90 Schattendolch | AS_Attack11 | Der bereits ausgewählte Durchstoß. |

AS_Attack15 bleibt ein Dolchkandidat ohne feste Skillzuordnung. Kunai Todesstoß (#70) ist für die Vorschau Anim 25, Frames 27–57, zugeordnet. Für Überschallklinge (#115) ist eine eigene Bewegung vorgesehen. Die oben gelisteten Angriffsclips sind auf Quinn retargetet und im nativen Schurkenpfad zugeordnet.

## DualDagger_AnimSet – weitere Auswahl

Die drei im Spiel verwendeten In-Place-Angriffe liegen auf dem Projektskelett.
`Anim_1` ist Wirbelnde Klinge (#126) über `A_DualWield_Spin_Quinn`.
`Anim_20` ist Klingentornado (#65) über `A_RogueSkill_065_Game`.
Der Ausschnitt aus `Anim_25` ist Kunai Todesstoß (#70) über
`A_RogueSkill_070_Game`. Die vollständige Quinn-Kopie und der Ausschnitt
bleiben unter `/Game/Combat/Animations/Candidates/DualDaggers` verfügbar.
Eine Dolch-Auto-Attack-Zuordnung ist offen.

Das Quellpaket und seine drei Retargeting-Werkzeuge liegen außerhalb des Repos
in `E:/CelestAbyss_UE/AssetArchive/DualDagger_AnimSet`. Zum erneuten
Retargeting sind die dort gesicherten Content-Pfade und das Projektskelett nötig.

Frühere Auswahl aus UE5/Combat_Anims/In-Place im Testprojekt animation_project:
- Anim_10: alternative Rundumbewegung, Verwendung offen.
- Anim_17: für eine mögliche Self-Buff-Aktivierung behalten; konkreter Buff offen.
- Einzelangriff: Suche läuft. Ein einzelner Abschnitt aus einer Kombination kommt infrage, sobald der passende Clip feststeht.

## Spielanbindung beim Ziehen

Abenteurer und Schurke starten den Ziehclip beim Wechsel von verstaut zu anvisiert. Beim Abenteurer ist der ursprüngliche Rückendock im lokalen Raum von spine_03 auf die rechte Schulter gespiegelt. Abstand zum Rücken und Höhe folgen der ursprünglichen Befestigung. Die Schneide verläuft über den Rücken nach links unten. Die Waffe wechselt an Quellframe 60 bei 88 fps auf die rechte Hand. Bis zum Ende des Ziehclips gilt der Bereitschaftsgriff. Der Autoangriff per Rechtsklick wartet bei verstautem Schwert mit Annäherung und Angriff, bis der Ziehclip beendet ist.

Beim Schurken hält der neue Clip `A_Draw_DualDaggers_InPlace` den horizontalen Mittelpunkt der Standfüße auf dem Mittelpunkt der Feldhaltung. Die maximale gemessene Abweichung über 181 Frames beträgt 0,0006 cm. Bis zum Griffmarker an Quellframe 126 bei 96 fps gelten die bestehenden verstauten Docks. Zielverlust bricht den Ziehclip bei beiden Klassen ab.

Der Nachtest mit Dieter am Dedicated am 15.11.2026 bestätigte das Schwert außerhalb des Körpers in der neutralen Haltung. Rechtsklick ohne vorgewähltes Ziel wählte Testziel 20. Während des Ziehens blieb der Charakter am Start. Die Ankunft wurde 2,044 s nach der Zielwahl protokolliert, der erste bestätigte Autoangriff 0,203 s später. Die nativen Kampf- und Frontend-Regressionen sind bestanden.

## Schurken-Vergleichsmap

Die Map `/Game/Combat/Previews/RogueSkills/L_RogueSkillLoops` zeigt 12 Kampfstationen der Klasse `villian`. Buffs einschließlich Dunkler Schleier sowie Tamen, Beschwören und Zurückrufen sind für eine eigene Sichtungsrunde ausgeblendet. Die Vorschau zeigt Körperclips und die beiden vorhandenen Kampfgriff-Docks. Kampfmechanik, Effekte und tatsächliche Skill-Trefferzeiten werden in der Vorschau nicht ausgeführt.

Im nativen Zweig teilen #27 und #90 weiterhin `A_Rogue_Thrust`. In der Vorschau verwendet #92 Schattenschlag den vorher bei #90 gezeigten `A_Rogue_BloodBlade`. #90 Schattendolch kombiniert die ersten 0,70 s aus `AS_GS_Dodge_FL` mit einer eigenen Armbewegung. Die Klingen kreuzen sich vor der Brust bei weiter vorn liegender linker Hand. Links schneidet zuerst nach außen und unten, rechts folgt fünf Vorschauframes später. Der Rückschritt gehört zum Neustart der Vorschau. #17 zeigt Attack D 02 von Quellzeit 0,20 bis 1,08 s, ohne horizontale Root-Fahrt und mit je 0,20 s Übergang von und zur Dolch-Kampfgrundhaltung. Beide Hände folgen dabei dem Quellclip. Stationen ohne Clip zeigen die Kampfgrundhaltung.

Anim 20 ist in der Vorschau Klingentornado #65 zugeordnet. Der Ausschnitt Frames 27–57 aus Anim 25 ist in der Vorschau Kunai Todesstoß #70 zugeordnet. Seine Schleife zeigt drei schnelle Ausführungen bei 1,6-facher Clipgeschwindigkeit mit 0,1 s Übergang zwischen den Ausführungen. Die vollständige Fassung von Anim 25 ist als Quellasset vorhanden. AS_Attack15 bleibt allgemeiner Dolchkandidat in SwordAnimations. Anim 10 ist als Rundumbewegung und Anim 17 als mögliche Selbstbuff-Geste vorgemerkt. Beide haben weiterhin keine Skillnummer und erscheinen nicht als gebundene Spielclips in der Vergleichsmap.

Für die Sichtung läuft jeder Vorschauclip als eine durchgehende Schleife mit je 18 Frames Übergang von und zur Kampfgrundhaltung, bei #17 und #90 mit je 12 Frames. Der Körperclip beginnt und endet in derselben Haltung. Die geprüften Positionen von Root, Becken, Händen und Füßen stimmen an der Schleifennaht auf unter 0,01 cm überein. Die geglätteten Schleifen liegen ausschließlich in der Vorschau-Map unter RogueSkills.

### Sichtung der Vorschau

- #126 Wirbelnde Klinge und #20 Brecher des Lichts sind für die erste Animationsrunde akzeptiert. Das Tempo von #20 nach Sichtung der übrigen Angriffe prüfen und gegebenenfalls erhöhen.
- #90 Schattendolch zeigt den Entwurf für Vorstoß und Kreuzschnitt. #92 Schattenschlag zeigt den vorher bei #90 gezeigten Clip zur Sichtung. #27 Dunkler Schlag zeigt weiterhin den Durchstoß und bleibt zur erneuten Sichtung vorgemerkt.
- Für #91 Schattenfalle und #111 Sturmklinge fehlen noch eigene Animationen.
- #113 Tödlicher Tanz hat eine eigene Acht-Puppen-Vorschau. Für das Spiel kombiniert `A_Rogue_DeadlyDanceHop` eine Dash-Pose mit einem kurzen Schnitt im Rhythmus von rund 0,27 s pro Kontakt. Die Dedicated-Zielsuche beginnt beim gewählten Ziel und entscheidet danach pro Sprung neu. Bei vergleichbaren Treffervorgeschichten variiert die Auswahl unter erreichbaren Zielen.
- #115 Überschallklinge zeigt Attack D 01 aus SimpleGreatSwordAnim bei Originaltempo in der Vergleichsmap.
- Für Tamen, Beschwören und Zurückrufen ist eine gemeinsame Animation vorgesehen.
- #238 Attentäter ist ein Selbstbuff.
- Für die nächste Feinarbeit stehen #90 Schattendolch, #27 Dunkler Schlag und das Tempo von #20 Brecher des Lichts an.

## Spielanbindung der Vorschauauswahl am 20.11.2026

`BuildRogueRuntimeBindings.py` extrahiert die ausgewählten Aktionen aus den gespeicherten
Vorschauclips in sieben eigene `A_RogueSkill_###_Game`-Assets unter
`/Game/Combat/Animations/Rogue/Skills`. Die Vorschauassets bleiben erhalten.
Wartezeiten vor/nach der Aktion und der Rücksetzschritt von #90 gehören nicht in
die Spielclips. Die normalen Rückkehrübergänge bleiben erhalten; #70 und #90
kehren nach ihrer einzelnen Aktion geglättet zur Kampfgrundhaltung zurück.
Horizontale Root-Fahrt wird nur in diesen neuen Spielkopien entfernt; die Kapsel
bleibt durch die vorhandene Dedicated-Mechanik geführt. Fuß-IK-Marker folgen den
authored Füßen. Der Zahlenbericht liegt in
`unreal/AnimationWork/Rogue/runtime-bindings.json`; er belegt keine vollständige
Mesh-Kollisionsprüfung und keine persönliche Sichtabnahme.

| Skill | Spielclip / Zuordnung |
| --- | --- |
| #17 Blutklinge | Ausgewählter Attack-D-02-Ausschnitt aus der Vorschau |
| #20 Brecher des Lichts | Ausgewählter Kreuzhieb mit Übergängen aus der Vorschau |
| #27 Dunkler Schlag | Bestehender Durchstoß bleibt erhalten |
| #65 Klingentornado | Anim 20; Start erst bei bezahlter Ausführung, Abspieldauer aus dem bestätigten Dedicated-Zeitfenster |
| #70 Kunai Todesstoß | Ein schneller Wurf aus dem ausgewählten Anim-25-Ausschnitt je tatsächlicher Aktivierung; die drei Demonstrationswürfe der Vorschau werden nicht je Aktivierung abgespielt |
| #90 Schattendolch | Ausgewählter Vorstoß mit Kreuzschnitt; Start beim autorisierten Vorstoß statt doppelt während Vorbereitung und Vorstoß |
| #92 Schattenschlag | Zuvor nur in der Vorschau zugeordneter Blutklingen-Clip |
| #115 Überschallklinge | Ausgewählter Attack D 01 aus der Vorschau |
| #126 Wirbelnde Klinge | Bestehender Dual-Dagger-Spin bleibt erhalten |

Der allgemeine Orb-Windup darf zugeordnete Schurkenaktionen nicht überschreiben.
Die Skillmontage schützt ihre Rückkehr weiterhin vor Auto-Attacks. Schaden,
Trefferzahl, Kosten, Cooldowns, Tarnungsregeln und Charakterdaten werden durch
diese Animationsanbindung nicht geändert. Es werden keine zusätzlichen
Ausführungsdaten in die replizierten Skillkataloge aufgenommen.

Übernahme: gemeinsamer Plugin-Build und Kampf-/Frontend-Freigaben, danach
`InstallRogueSkillBindings.ps1` mit Sicherung und Hashabgleich. Die neue native
Gruppe `Celest.Skills.RoguePresentation` prüft installierte Assets, Skelett und
Startbedingungen. `Celest.Skills.RogueArea` prüft zusätzlich den überschreibenden
Windup (auch bei noch nicht replizierter Skillnummer), Montagepriorität, Abbruch
und Klingentornado-Dauer im Ausführungsfixture.

Abschlussnachweis: Build erfolgreich; alle 42 nativen Kampfgruppen sowie 14
Frontendtests mit 29 isolierten HTTP-Aufrufen bestanden. Keine vorhandenen
Testfehler in diesen Integrationsgruppen festgestellt. Bekannte UE-Deprecation-
Warnungen im bestehenden Code bleiben bestehen. Sieben Spielclips und das
Plugin sind mit Sicherung und SHA-256-Abgleich im eigentlichen Spielprojekt
installiert. Schurki ist danach über normalen Login, Ticket und Dedicated-
Admission beigetreten; Pawn, 26 Werte, 32 Skills und HUD sind sichtbar geladen.
Die Sitzung bleibt zur persönlichen Sichtung offen. Der einzelne Live-Beitritt
ist keine Abnahme aller Angriffsbewegungen, Kontaktzeitpunkte oder der Tarnung
aus Sicht eines zweiten Clients.

Offene Überarbeitung nach der persönlichen Spielsichtung: echte Schurken-Auto-Attacks,
Schattenfalle #91, Sturmklinge #111, Dunkler Schlag #27, Tempo/Übergänge weiterer
Angriffe und seitliches Gleiten beim Waffenziehen. Separat gesammelt bleiben
Dolchpositionen, Tarnung samt Dedicated-/Mehrclienttest, Buffs und die gemeinsamen
Tamen-/Beschwören-/Zurückrufen-Bewegungen. Die Zweihand-Auto-Attacks von Butcher
und Abenteurer sind ein anschließendes gemeinsames Arbeitspaket.

### Persönliche Spielsichtung nach der Anbindung

Beobachtungen des Nutzers am 20.11.2026; die folgenden Punkte wurden noch nicht
durch weitere Änderungen bearbeitet:

- Blutklinge #17 und Kunai Todesstoß #70 sehen gut aus. Tödlicher Tanz #113 ist
  ausdrücklich sehr gut und in Ordnung; diese Arbeitsstände erhalten.
- Dunkler Schlag #27 wird verworfen und braucht eine andere/eigene Bewegung.
- Brecher des Lichts #20 lässt sich anwählen, aber ohne sichtbare Animation,
  Cooldown oder erkennbaren besonderen Schaden. Daher die tatsächliche
  Skillaktivierung/Ausführung untersuchen, nicht nur die Animationszuordnung.
- Sturmklinge #111: Angriff und Cooldown scheinen zu funktionieren, Animation
  fehlt weiterhin. Schattenfalle #91 und Schattendolch #90 wurden ebenfalls als
  nicht passend/funktionierend beobachtet; genaue Fehlerursache noch prüfen.
- Beim Schattenschlag #92 (im Gespräch „Schatteneinschlag“) erscheint der
  Schadensimpact sofort, der sichtbare Stich aber später. Kontaktzeitpunkt gegen
  Animation prüfen. Bewegung selbst noch nicht endgültig abgenommen.
- Überschallklinge #115 und Wirbelnde Klinge #126 wurden ausgeführt; daraus noch
  keine ausdrückliche gestalterische Einzelabnahme ableiten.
- Rechtsklick zum direkten Auto-Attack zeigt weiterhin Ziehen und Herangleiten,
  anders als die getrennte Zielwahl mit Tab. Vorlaufen und gleichzeitiges Ziehen
  sind grundsätzlich akzeptabel, sofern die Füße laufen und der Nahabstand stimmt.
  Fußarbeit, Ziehübergang und Zielannäherung später gemeinsam prüfen.
- Klingentornado #65 zeigte zuletzt zwei Treffer und ein Verfehlen am Einzelziel.
  Aktueller Vertrag und native Regression: insgesamt bis zu sechs Einzeltreffer,
  maximal drei je Gegner. Ein Gegner erhält daher höchstens drei Versuche;
  zwei Gegner je drei, drei Gegner je zwei, sechs Gegner je einen. Verfehlen
  kann die Zahl sichtbarer Schadensereignisse weiter verringern. Eine Mindestzahl
  von drei Gegnern ist nicht erforderlich. Keine neue Trefferregel beschlossen.

### Brecher des Lichts und Schattenschlag: Ausführung und Kontaktphasen

Untersuchung am 20.11.2026 nach dieser Sichtung:

- Für Brecher des Lichts #20 fehlte die Aufnahme in den ausführbaren
  Nahkampf-Katalog vollständig (`projectileRanks` war leer). Die frühere
  Animationszuordnung allein konnte daher keinen Angriff starten.
- `data/basic-melee-execution.json` nimmt #20 jetzt in den vorhandenen
  Dedicated-Katalogpfad auf. Die bestehenden zehn Rangkurven bleiben erhalten:
  234–567 Grundschaden **je** Treffer, 164–398 Mana einmal je Aktivierung und
  52–43 Sekunden Cooldown. Keine Balance- oder Charakterdatenmigration.
- Der Native-Pfad `CelestRogueTimedStrike.cpp` führt die zwei Kontakte über die
  gemeinsame Schadensberechnung und `TakeDamage` aus. Kosten/Cooldown beginnen
  einmalig beim ersten gültigen Kontakt. Nach einem gelandeten nichtkritischen
  ersten Treffer ist der zweite garantiert kritisch; nach einem kritischen
  ersten Treffer wird der zweite normal geprüft. Der tatsächliche Ausgang des
  ersten Wurfs kommt als rein serverseitige Receipt aus der Schadensausführung,
  auch beim Trainingsziel. Es wird dafür kein zweiter Treffer-/Critwurf gemacht.
  Für den weiterhin offenen Fall eines verfehlten ersten Treffers bleibt der
  zweite beim normalen Wurf; keine neue Miss-Bonusregel eingeführt.
- Die Kontaktphasen beziehen sich auf die bereits ausgewählten Spielkopien bei
  unverändertem Ausführungstempo und 60 fps: #20 Quellframes 71 und 104, #92
  Quellframe 37 (führender Dolch). Die ersten 18 Quellframes bilden die
  Vorbereitung. Nur dieser Abschnitt wird auf die tatsächliche Castzeit
  angepasst; die nachfolgende Angriffsbewegung bleibt bei Originaltempo.
  Ohne Castzeit wird die Vorbereitung übersprungen. Damit trifft #20 bei
  53/60 und 86/60 Sekunden; #92 nach 0,1 s Vorbereitung plus 19/60 s Angriff,
  insgesamt rund 0,417 s. Zwei Animationssegmente bilden dieselbe Zeitachse
  auf dem Client ab; die vorhandenen Clips werden nicht umgebaut.
  Das sind Integrations-Arbeitsstände für die Sichtprüfung,
  keine endgültige Freigabe von Tempo oder Treffereffekten.
- Schattenschlag #92 verwendet denselben Kontaktpfad für genau einen Treffer.
  Die alte sofortige Ausführung nach 0,1 s darf ihn nicht mehr vorzeitig
  auslösen. Seine einsekündige Sichtbarkeit beginnt beim tatsächlichen Kontakt;
  die ursprüngliche Tarnungsdauer wird weiterhin nicht verlängert.
- Abbruch, Tod/Lebenswechsel, Kontrollwirkung, Zielverlust und Entfernung werden
  vor jedem Kontakt geprüft. Eine abgebrochene bereits bezahlte Zweierfolge
  erzeugt keine weiteren Kontakte und keine zweite Zahlung.
- Schattendolch #90 ist der vorhandene Vorstoß mit vor der Brust gekreuzten
  Dolchen und abwärts/außen geführtem Schnitt. `A_RogueSkill_090_Game` und seine
  Zuordnung bleiben erhalten; er ist keine neu zu entwerfende fehlende Bewegung.
  Der bestehende Vorstoß benötigt aktive Tarnung und startet den Clip erst beim
  autorisierten Bewegungsbeginn. Seine Mechanik wird durch diese zwei
  Kontaktkorrekturen nicht umgebaut.

Die neue native Gruppe `Celest.Skills.RogueTiming` deckt die Zweierfolge,
Crit-Abhängigkeit, einmalige Zahlung, Kontakt-Zeitgrenzen, doppelte Callbacks,
Abbruch, Entfernung und Lebenswechsel ab. Die Tarnungsregression prüft beim
Schattenschlag zusätzlich ausbleibenden vorzeitigen Schaden und den Reveal
ab Kontakt. Es wurden keine Felder der replizierten Skill-Rangstructs ergänzt.

Installierter Prüfstand einschließlich Cast-Phasentrennung und Trainingsplatz:
17 gezielte Backendtests, fünf Layouttests, der native Build, alle 45 Kampfgruppen
(einschließlich vollständiger Katalog-/Tarnungsprüfung) sowie 14 Frontendtests
mit 29 isolierten HTTP-Aufrufen bestanden. Keine Testfehler in diesen
Freigabegruppen. Der separat reproduzierte ältere Armbrust-Standhöhenfehler
bleibt offen (siehe `weapon-transition-zones.md`); bestehende UE-Deprecation-
Warnungen unverändert.

Am 20.11.2026 nach regulärem Dedicated-Beitritt mit Schurki am neuen DPS-Ziel
über die vorhandene Skilltaste 4 geprüft: #20 spielt die Angriffsbewegung und
liefert zwei bestätigte Kontakte (763,60 normal, 1374,48 kritisch), einmalige
Manazahlung und einen sichtbaren Cooldown. Backend und Dedicated wurden mit dem
neuen ausführbaren Katalog neu gestartet. Die abschließende Live-Kontaktsichtung
von #92 bleibt offen; während des anschließenden Versuchs übernahm der Benutzer
wieder die Spielsteuerung. Keine Mehrclient-Sichtprüfung daraus ableiten.

### SimpleGreatSwordAnim archiviert am 22.11.2026

Die Zweihand-Ausweichrolle `A_Greatsword_Roll`, die Abenteurer-Angriffe
`A_Adventurer_106_Game` und `A_Adventurer_251_Game`, die Zerstörer-Drehung
`A_Butcher_87_ChargeC` und die Schurkenfassung `A_RogueSkill_115_Game` liegen
unter `/Game/Combat/Animations` auf dem Projektskelett. Die bereits zugeordneten
Clips sind unabhängig vom Quellpaket.

Der Bodentreffer des Zerstörers (#96) und die drei Phasen des Sitzens laden
aus `CrystalGreataxe/Schmetterschlag/A_Butcher_96_Bodentreffer` und
`Shared/Sitting/A_Sit_{Start,Loop,End}`. Gemeinsam vorhandene Knochenspuren und
Cliplängen sind übernommen. Fünf weitere Kopien unter `Greatsword/Review`
erhalten die Quellen für elf Vergleichsszenen. Das vollständige Paket ist unter
`E:/CelestAbyss_UE/AssetArchive/SimpleGreatSwordAnim` wiederherstellbar.

Das Abenteurer-Zweihandschwert verwendet einen 4,2 Sekunden langen Komboclip
(`A_Standing_Melee_Combo_Attack_Ver_2`) mit drei einzeln ausgelösten
Auto-Attacks. Die drei Animationsabschnitte bleiben Teil desselben Assets.
