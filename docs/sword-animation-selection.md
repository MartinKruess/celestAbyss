# SwordAnimations – Auswahl

Kopien unter /Game/Combat/Animations/Candidates/SwordAnimations.
Die Zuordnungen beschreiben die geplante Verwendung.

- Attack: AS_Attack11 für Schattendolch (Skill #90). AS_Attack15 für Dolch, AS_Attack16 für mehrere Zweihandwaffen. AS_Attack23 und AS_Attack21 bleiben Einhand-Kandidaten. AS_Attack9 hat einen stärkeren Rückzug und wurde für den Durchstoß verworfen.
- Inspect: AS_Inspect1 und AS_Inspect2 für Objekte, AS_Inspect9 als Kandidat für Waffen.
- Unsheathe: AS_Unsheathe3 für Ritter, AS_Unsheathe12 für Schurke, AS_Unsheathe16 für Abenteurer, AS_Unsheathe18 für Bogen und Armbrust (Zweihandaxt optional), AS_Unsheathe20 für Einhandaxt und kleinen Streitkolben. Große Streitkolben können die Ziehbewegung einer Zweihandwaffe teilen.
- Idle: AS_Idle5 und AS_Idle6, Klassen noch offen.


Retargets auf das Spielerskelett unter /Game/Combat/Animations/WeaponDraw: A_Draw_Knight (3), A_Draw_DualDaggers (12), A_Draw_Adventurer (16), A_Draw_BowCrossbow (18), A_Draw_OneHandAxeMace (20). Gameplay-Anbindung offen.

## Schurke – fest ausgewählte Angriffsclips

| Skill | Clip | Ablauf für die spätere Spielanbindung |
| --- | --- | --- |
| #17 Blutklinge | AS_Attack21 | Ein Treffer; die angestrengte Rückziehbewegung stellt den Lebensentzug dar. |
| #20 Brecher des Lichts | AS_Attack16 | Zwei schnelle Treffer. Die zwei Trefferzeitpunkte beim Kreuzhieb separat abstimmen. |
| #27 Dunkler Schlag | AS_Attack11 | Ein unmittelbarer Treffer. Teilt den Clip mit Schattendolch. |
| #90 Schattendolch | AS_Attack11 | Der bereits ausgewählte Durchstoß. |

AS_Attack15 bleibt ein Dolchkandidat ohne feste Skillzuordnung. Kunai Todesstoß (#70) ist für die Vorschau Anim 25, Frames 27–57, zugeordnet. Für Überschallklinge (#115) ist eine eigene Bewegung vorgesehen. Die oben gelisteten Angriffsclips sind auf Quinn retargetet und im nativen Schurkenpfad zugeordnet.

## DualDagger_AnimSet – weitere Auswahl

Quelle: UE5/Combat_Anims/In-Place im Testprojekt animation_project.
- Anim_1: Wirbelnde Klinge (#126); als A_DualWield_Spin_Quinn retargetet und im Spielprojekt zugeordnet.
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
