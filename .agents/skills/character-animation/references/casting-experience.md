# Bisherige Erfahrung: humanoide Zauberanimationen

Stand: 27. Oktober 2026. Diese Beispiele betreffen die vorhandenen Mannequin-Prototypen, keine fertige allgemeine Animationsbibliothek. Der Nutzer beurteilt beide Bewegungen als gute Arbeitsstände. Timing, Effekte und weitere Details werden später zusammen feinjustiert.

## Projekt und Werkzeuge

- Repository: `D:/Projects/celestAbyss`.
- Aktuelles lokales Spielprojekt: `E:/CelestAbyss_UE/CelestAbyss/CelestAbyss.uproject`.
- Aktuelle Engine: `E:/Unreal_Engine_5.8/UE_5.8`. Vor Verwendung prüfen, ob diese lokalen Installationen noch vorhanden sind.
- Gemeinsame Pose-/Bein-IK-Mathematik: `unreal/GestureRig.py`; Authoring-Skripte und Validatoren unten.
- Ausführliche Integrationsdetails: `docs/frontend-level.md`. Die obere aktuelle Korrektur hat Vorrang gegenüber dort dokumentierten älteren Zwischenständen.
- UAsset-Kopien im Repository: `unreal/FrontendApiHost/Content/Combat/Animations/Prototypes/`. Das im Editor geladene Asset gezielt aktualisieren und speichern; nicht eine extern neu geschriebene Datei als bereits im Editor aktualisiert ausgeben.
- Vor geometrischen Überarbeitungen die aktuelle Version wiederherstellbar sichern. Lokale Zwischenberichte/Sicherungen liegen unter `tmp/`; sie sind ignoriert und keine dauerhafte Wissensquelle für andere Checkouts.
- Für Unreal-UI die verfügbare Computer-Use-Fähigkeit samt ihren Anweisungen verwenden. Editor nicht für reine Assetänderungen unnötig neu starten oder native Plugin-Builds auslösen. Vor Authoring PIE beenden; vorhandene Werkzeuge prüfen diesen Zustand.

## Zweihändiger Wind-Handflächenstoß

- Asset: `/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft`.
- Authoring: `unreal/BuildWindGesture.py`; gespeicherten Clip prüfen mit `unreal/ValidateWindGesture.py`.
- Idle → Transition 0,15 s → Hände nach vorne/unten 0,10 s → Halten 0,20 s → Stoß 0,10 s. Die Phasen ergeben 0,55 s bis Release, trotz einer früher gesprochenen Gesamtzeit von 0,45 s. Rückkehr endet bei 0,80 s.
- Leicht vorgeneigter, gespannter Oberkörper; beim Stoß Schultern mitnehmen und Arme fast vollständig strecken. Vorbereiteter breiter Stand, Schritt unterstützt den Stoß.
- Konkrete Fuß-/Atemframes stehen im Authoring-Skript. Nicht aus dem Gedächtnis neu erfinden: rechter Kontakt Frame 10–12, linker Stoßschritt 27,5–34; Einatmen 13–23, Halten 23–26, Ausatmen 26–33.
- Die zunächst statische Sammelpose erhielt eine minimale Brustbewegung. Nutzer hat die subtile Stärke nach langsamer Sichtprüfung akzeptiert. Nicht automatisch verdoppeln oder einen großen Atemzyklus in jeden kurzen Skill pressen.
- Verwendbarkeit für Wind und mögliche Barrieren diskutiert; daraus noch keine fertigen zusätzlichen Skills oder VFX ableiten.

## Kugelaufbau und rechter Handflächenstoß

- Asset: `/Game/Combat/Animations/Prototypes/A_OrbPalmDrive_Draft`.
- Authoring: `unreal/BuildOrbPalmDrive.py`; Validator: `unreal/ValidateOrbPalmDrive.py`.
- 60 fps, 73 Keys, 1,20 s. Grundpose ab Frame 10, Aufbau bis 18, abgestimmte zweite Position bei 25; Stoß bis 39 (0,65 s), Halten bis 51 (0,85 s), Rückkehr bis 72. Alte `PHASES`-Einträge für den Grundentwurf allein beschreiben nicht die nachträgliche Authoring-Überarbeitung ab Frame 25; den vollständigen aktuellen Code lesen.
- Kugel wird zwischen beiden Händen vor der Brust geformt, nicht vor dem Bauch. Platz für die Kugel lassen, Ellenbogen außen/oben, Finger leicht gekrümmt. Rechte Schulter und Ellenbogen gehen in der Vorbereitung zurück, Brustkorb leicht mitdrehen; Becken passend gegenführen.
- In Position 2 liegt die Kugel bei der rechten hinteren Hand. Diese führt den Stoß, die linke Hand weicht zurück. Der rechte Fuß setzt gleichzeitig vor und endet vor dem linken. Links bleibt der Stützkontakt fest. Frühere linkshändige Ausstoßversuche wurden verworfen.
- Die zuvor akzeptierten Frames 0–25 bleiben bei Ausstoßkorrekturen erhalten. Hüfte folgt dem vorbereitenden Schritt zwischen 10 und 17 um etwa 1,5° und löst die Gegendrehung bis 25 auf.
- Aktueller Stoß: rechter Schritt 58 cm, 5 cm Hub, Gewicht etwa 12 cm nach vorne. Becken dreht 18°, Brustkorb zusätzlich 36°, linke Clavicula 24° zurück. Das sind Parameter dieses Clips, keine Standards für neue Animationen.
- Linke Schulter geht relativ zum Becken rund 21 cm zurück. Der Oberarm führt die Hand außen um den Rumpf; Ellenbogen öffnet ab 27 bis 39 um seine aus der Ausgangspose abgeleitete Scharnierachse bis zu 10° Restbeugung. Beim Verkürzen dieser Bewegung die Bahn und Körpermitnahme neu prüfen.

### Fehler, die nicht wiederholt werden sollen

1. Die hintere linke Hand wurde zunächst einem Zielpunkt angenähert, während Schulter und Ellenbogen zu wenig mitgingen. Eine gerade Handbahn kam der Schulter zu nahe; der IK-Pol schlug um. Anschließendes Glätten von Quaternionen beseitigte einzelne Sprünge, ließ aber anatomisch falsche Zwischenposen bestehen.
2. Lokale Ober-/Unterarmrotationen einfach zwischen zwei Posen zu interpolieren garantierte keine richtige Ellenbogenbeugung. Der finale Ersatz führt den Oberarm räumlich und verändert die Unterarmbeugung nur um die festgelegte Scharnierachse. Unterarmroll und Ellenbogenbeugung auseinanderhalten.
3. Der Kopf wurde an einer Weltposition gehalten und zusätzlich mit der Vorwärtsverschiebung mitgenommen. Die lokale Kopftranslation überbrückte dadurch den Abstand zur gedrehten Wirbelsäule; von vorne wirkte der Hals verzerrt. Stattdessen natürliche Knochenabstände erhalten, Gegenrotation auf Hals und Kopf verteilen und die Blickrichtung unabhängig vom Handziel halten.
4. Die erste Prüfung bestätigte Stetigkeit, Kontakt und Timing, aber keine anatomische Plausibilität. Künftig nicht mit „Armkorrektur bestanden“ eine vollständige anatomische Prüfung suggerieren. Der aktuelle Validator prüft zusätzlich Beugeebene/-richtung, monotone Streckung, Kopfversatz und Schultermitnahme; er ersetzt die Sichtprüfung nicht.
5. Die Seitenansicht verdeckte Fehler, die von vorne deutlich waren. Draufsicht und Frontansicht auch in Zwischenframes prüfen, besonders 28–35. Der Nutzer prüft häufig langsam und frameweise.

## Gemeinsame Atemebene

- Native Implementierung: `unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Public/CelestBreathing.h` und zugehörige private Implementierung; Einrichtung durch `unreal/ConfigureSkillBreathing.py`.
- Post-Process-Graph `/Game/Combat/Animations/ABP_CelestBreathing`, Parent `CelestBreathingAnimInstance`; Profilmetadaten `CelestBreathingProfile`.
- Ruhige Grundatmung: unabhängiger Vier-Sekunden-Takt, etwa ein Viertel der Stärke des Wind-Atemversuchs. Castspeed setzt diesen Takt nicht zurück. Zusätzliche Belastungsatmung folgt den relativen Phasen des Montage-Clips.
- Profile: `Quiet`, `Charging`, `Forceful`, `Authored`, `Suppressed`. `Authored` und `Suppressed` verhindern die passende zusätzliche Atembewegung. Wind verwendet `Authored`, weil seine Atmung bereits gebacken ist. Orb verwendet `Forceful`; seine reine Sequenzvorschau zeigt die gemeinsame Montage-Atemebene nicht.
- Nicht für jeden Skill erneut starre Atemframes verlangen. Profil/relative Phasen passend zur Belastung wählen; individuelle Anpassung nur, wenn die konkrete Bewegung sie braucht. Kleine Heilsprüche können mit ruhiger Atmung auskommen.
- Root, Beine und Fußkontakte durch die Atemebene erhalten. Hand-IK-Marker in Eltern-vor-Kind-Reihenfolge synchronisieren, insbesondere `ik_hand_gun` vor den Hand-Kindmarkern. Doppelatmung vermeiden.

## Kurzer physischer Eigenbuff (29. Oktober 2026)

- Separate Standvariante `/Game/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft`, ursprünglicher Sammelclip bleibt erhalten. Linker Fuß etwa 7 cm zurück, beide Füße je 3,5 cm nach außen, geringe Knie-/Hüftbeugung, Oberarme leicht hinaus, Unterarme leicht angehoben und zurück zum Idle. Nacheinander umsetzen mit Gewichtsausgleich, beide Füße nie gleichzeitig angehoben. Front/Seite/Draufsicht und Schrittphasen betrachtet; Nutzer akzeptiert den Arbeitsstand zur Integration, Feinabstimmung später.
- Authoring 0,9 s, Runtime-Montage vorläufig auf 0,5 s skaliert, Flammenkosmetik 1,2 s. Effektdauer ist keine zusätzliche Angriffssperre. Waffenabhängige Griff-/Überschneidungsprüfung noch offen.
- Farbzuordnung vom Nutzer ausdrücklich korrigiert: physischer Angriff rot, physische Verteidigung orange. Die blaue Flammenprobe ist keine Freigabe für Magiebuffs; magischer Angriff und magischer Schutz erhalten später eigene geplante Effekte.

## Vorhandener Sterbeclip und eingefrorene Editorpose (29. Oktober 2026)

- Für den ersten Todesablauf vorhandenen Quinn-kompatiblen `A_Herby_DieAnim` unverändert verwendet. Die geprüften kurzen `MM_Death_Front/Back/Right`-Clips zeigten im letzten Frame noch keine vergleichbar vollständige Liegepose. Auswahl ist eine Arbeitsfassung, keine neu ausgearbeitete Fallbewegung oder Waffenfreigabe.
- Fallzwischenpose und Endpose aus Front, Seite und oben gerendert. Post-Process-Atmung für die Leiche unterdrücken und beim Wiederbeleben restaurieren.
- Bei eingefrorenen Single-Node-Posen im unbeaufsichtigten Editor genügte `SetPosition` allein nicht: Screenshots zeigten weiter die Referenzpose. `PreviewAnimationPose` wertet explizit mit `TickAnimation(0,false)` und `RefreshBoneTransforms` aus und aktualisiert die Renderdaten. Immer das tatsächlich gerenderte Ergebnis prüfen, statt aus gesetzter Zeit auf die sichtbare Pose zu schließen.

## Noch nicht erprobte Bewegungsarten

Importbefund vom 29. Oktober: 14 Mixamo-Downloads als separate Quinn-Kandidaten aufgenommen, Übersicht in `docs/animation-download-review-2026-10-29.md`. Enthaltene `Take 001`-Modellspur vom eigentlichen `mixamo.com`-Take unterscheiden. Unbegrenzte automatische Abtastung erzeugte teils 420/1.920 fps; Kandidaten mit expliziten 60 fps importieren. Gerenderte Zwischenposen und ausgewählte Seiten-/Draufsichten sind eine erste Sichtung, keine Freigabe für Waffen, Kontakte oder die Gameplaybewegung von Rollen/Überschlägen. Daraus noch keine neuen allgemeinen Fall-/Sprungregeln ableiten.

Vorwärtsrolle, Salto, Sprung/Absprung und Landung später anhand eigener Referenzen und gemeinsamer Korrektur erarbeiten. Dabei zusätzliche Zusammenhänge wie Impuls, Schwerpunkt, Bodenkontakt und Landung untersuchen, statt stehende Casting-Parameter zu übertragen. Neue gesicherte Erkenntnisse anschließend hier ergänzen oder bei wachsendem Umfang in eine eigene, aus `SKILL.md` verlinkte Referenz auslagern.

## Schildansturm: akzeptierter Entwurf (30. Oktober 2026)

Nutzer hat die kopierte Vorlage `/Game/Weapon_Shield_Animations/Animations/Anim_Weapon_Shield_Attack_stormforwards` ausgewählt und den separaten Lauf-Einschub ausdrücklich als „richtig gut“ abgenommen. Original: 30 fps. Nach Originalframe 3 folgen kurze Übergänge und eine schnellere Laufphase aus dem Schildpaket; danach bleibt der ursprüngliche Stoß erhalten. Im Entwurf stammen Beine/Becken aus dem Schildlauf, Oberkörperrichtung und Armhaltung aus der Vorbereitung; die Wirbelsäule gleicht die Beckendrehung aus. Ein separater Laufloop ermöglicht distanzabhängige Dauer. Dies ist ein konkreter Arbeitsstand, keine allgemeine Regel für andere Anstürme, Waffen oder Körperformen. MM_Dash wurde wegen hohem Sprung und Schusswaffenhaltung verworfen.

Beauftragte Zuordnung: Schild-Angriff 06 für Schildstoß #94, Brecher der Deckung #19 und Brecher des Geistes #55. Neuer Ansturm für Schildsturm #95 und vorläufig Donnernde Lanze #23. Originale erhalten. Getrennte Quinn-Retargets, Start-/Lauf-/Abschlussclips und tatsächlichen Wirkzeitpunkt prüfen; die Abnahme einer in-place-Vorschau belegt keine fertige Bewegung oder Kollision im Spiel. Werkzeuge: `unreal/InspectShieldStorm.py`, `BuildShieldStorm.py`, `ReviewShieldStorm.py`, `RetargetShieldSkills.py`. Technischer Integrationsstand und Grenzen in `docs/frontend-level.md`.
## Bogen-Zustände (01.11.2026)

Nutzer beurteilt den ersten Ablauf Idle am Rücken, Ready, Prepare, Fight als gut ausgeführt; Posen und Griff bleiben Entwürfe. Rücken–Hand braucht ausdrücklich keine Greifanimation, nur direktes Umhängen. Beim Verstauen die gesamte Ebene aus Bogen und Sehne parallel zum Rücken drehen, nicht nur die Längsachse schräg stellen. Sonst steht die Sehne trotz korrektem Ankerabstand nach hinten ab; die Nutzer-Seitenansicht machte das sichtbar. Kleidung und Köcher später zusätzlich prüfen.

## Bogen und Rollen: bestätigte Trennung (02.11.2026)

Die überarbeiteten Prepare-/Fight-Posen wurden im Spiel vom Nutzer positiv beurteilt. Arbeitsassets unter /Game/Combat/Animations/Bow/ReferenceWork, exakte Sicherung unter unreal/AnimationWork/Bow/Accepted-20261102. Für dauerhafte Single-Node-Vorschauen OverrideAnimationData speichern und das Level erneut öffnen; nur SetAnimation/PlayAnimation belegt keine persistierte Vorschau. Beim Ausrichten nicht den Oberarm bis zur sichtbaren Verdrehung erzwingen: akzeptierter Fight verteilt kleine Korrekturen auf Becken, Kopf und Bogendrehung um den Handgriff. Schätzwerte sind keine anatomischen Grenzen.

Stand To Roll ist die ausgewählte Vorlage für die Ausweichrolle. Front Flip, Run To Flip und roll_forward sind für diesen Zweck verworfen, aber bleiben im Bestand. Ein Rollenclip muss mit der autoritativen Fortbewegung und Ein-/Ausblendung abgestimmt werden; die Auswahl der Vorlage ist keine Abnahme der Gameplaybewegung. WASD beim Auslösen gibt die kamerarelative Rollrichtung vor, die Figur dreht sich dorthin und verwendet weiterhin dieselbe Vorwärtsrolle.

Die zwischenzeitliche Zuordnung von Stand To Roll zum Gebundenen Schuss ist überholt: #53 bekommt zwei gleichzeitige Pfeile und eine zeitlich begrenzte Verlangsamung am Bodenanker. Keine Rolle beim Schuss. Details und Prüfnachweise in docs/bound-shot-ground-tether.md. Kettenschuss bleibt separat und unverändert.


### Ausweichrolle: Original ausdr�cklich angefordert (02.11.2026)

Nach dem Spieltest lehnt der Nutzer die Beinbewegung des bisherigen In-place-Ablegers ab. Neue Vorgabe: A_Mixamo_Stand_To_Roll unver�ndert mit vollst�ndiger Originall�nge und Autorenbahn verwenden; keine Begrenzung auf zwei Meter/eine Sekunde. Die gemessenen circa 2,37 Sekunden/4,28 Meter sind keine neue Vorgabe. Bei der Einbindung Originalpose und Gameplay-AnimBP getrennt pr�fen: Fu�-IK und Postprocess k�nnen einen korrekt retargeteten Clip im Spiel verf�lschen. Der neue Integrationsstand verwendet den Originalclip im Single-Node-Player und die aus demselben Asset gelesene horizontale Root-Bahn f�r die Kapsel; normale Animationsklasse danach wiederherstellen. Native Pr�fungen bestanden, gemeinsame Sichtabnahme dieses neuen Standes noch offen. Nicht aus bestandenen Techniktests erneut eine visuelle Freigabe ableiten.
