---
name: character-animation
description: Erstelle und überarbeite Charakteranimationen für CelestAbyss anhand von Posenreferenzen, natürlichen Bewegungsketten und gemeinsamer Sichtprüfung. Bei Posen, Bewegungsbahnen, Retargeting und der Abstimmung mit Zaubereffekten anwenden.
---

# Charakteranimationen für CelestAbyss

## Geltungsbereich

Der Erfahrungsschatz umfasst humanoide Zauberbewegungen sowie Bogen-, Armbrust- und Ritter-Waffenhaltungen, Fingerkorrekturen und einzelne Roll-/Angriffsanbindungen. Die konkreten Beispiele liefern keine vollständige Lösung für neue Rollen, Saltos, Sprünge, Landungen oder Laufbewegungen. Dafür später passende Referenzen und eigene Bewegungsketten erarbeiten. Menschliche Gelenkregeln gelten weiterhin, das Zusammenspiel muss neu beurteilt werden. Unmenschliche Beweglichkeit nur verwenden, wenn Kreatur, Rig oder Nutzerentwurf sie ausdrücklich vorsehen.

Für die bestehenden Unreal-Assets, Atemebene und konkreten Fehlerbeispiele bei Arbeit an Zauberanimationen zusätzlich [references/casting-experience.md](references/casting-experience.md) lesen. Das ist Projektwissen, keine Vorgabe, alle neuen Bewegungen aus diesen Clips abzuleiten.

Bei Händen, Waffenhaltungen, Retargeting oder Unterschieden zwischen Vorschau und Spiel zusätzlich [references/weapon-hands-experience.md](references/weapon-hands-experience.md) lesen. Dort stehen die konkreten Ritter-Erfahrungen und ihre Grenzen.

## Gemeinsamer Entwurfsprozess

- Ausgangs-Idle, Körperseite, Zielrichtung und Bewegungsphasen klären. Rechts/links beziehen sich auf die Figur; Bildseiten bei Bedarf separat benennen. Nicht versehentlich den beim Sammeln hinteren Kugelarm gegen den vorderen Hilfsarm austauschen.
- Nutzerbilder und Zeichnungen als räumliche Bewegungsbeschreibung lesen. Ein gebogener Pfeil beschreibt eine Bahn um den Körper, nicht nur einen Zielpunkt. Markierte Schritte und Schulterbewegungen laufen gegebenenfalls gleichzeitig. Unklarheiten über Richtung oder zeitliche Zuordnung gezielt klären.
- Fehlt eine brauchbare Vorlage oder ein passendes Repertoire, vor dem freien Entwerfen geeignete externe Referenzen recherchieren und untersuchen. Bei einer verlangten Referenzsuche beispielsweise drei passende Bewegungen vergleichen: Vorbereitung, Armweg, Körperdrehung, Fußarbeit, Release und Rückkehr. Nur tatsächlich betrachtete Details als analysiert ausgeben. Ein Standbild belegt keine Zwischenbewegung.
- Erst die vollständige neue Bewegung abstimmen. Autoattack-/Schnellzauber-Varianten danach ableiten, wenn beauftragt. Bestehende freigegebene Clips und bereits abgestimmte Frames erhalten; neue Familien getrennt anlegen.
- Kritische Posen langsam und frameweise prüfen, danach im vorgesehenen Spieltempo. Bei 60 fps Frames und Sekunden sauber umrechnen. Phasensummen prüfen, statt widersprüchliche Gesamtzeiten stillschweigend zu übernehmen. Beim Kürzen zuerst Vorbereitung/Halten sinnvoll anpassen; schnelle Casts dürfen nicht wie beschleunigte Tänze wirken.
- Gemeinsame Korrekturen zunächst auf den konkret besprochenen Abschnitt begrenzen. Ein technisch bestandener Check ist keine gestalterische Freigabe. Entwurf, akzeptierter Arbeitsstand und spätere Feinabstimmung mit Effekten unterscheiden.

## Bewegungsketten statt erzwungener Zielpunkte

Die Handposition ist das Ergebnis einer plausiblen Bewegung des gesamten Körpers. Ein erreichbares IK-Ziel und unveränderte Knochenlängen allein ergeben noch keine natürliche Pose.

- Schultergürtel und Oberarm führen den Armweg. Bei Reichweite und Kraft arbeiten Brustkorb, Becken und Stand mit. Bei weiterem Drehen/Greifen nötigenfalls Gewicht verlagern und Füße umsetzen. Unterstützung fließend einsetzen, bevor ein Gelenk am Anschlag steht.
- Keine feste Umrechnung zwischen Zentimetern Reichweite und Grad Beckenrotation verwenden. Wirkung hängt von Hebellänge, Ausgangshaltung und Fußstellung ab. Geschätzte Nutzermaße als Entwurfsrichtung behandeln und räumlich prüfen.
- Ellenbogen als Scharnier behandeln: Beugen und Strecken in seiner durch den Oberarm geführten Ebene. Unterarmdrehung um die Längsachse getrennt von Ellenbogenbeugung betrachten. Die Beugeebene darf mit der Schulter mitdrehen, aber nicht durch einen IK-Polwechsel plötzlich umschlagen. Bei fast gestrecktem Arm liegt der Ellenbogen annähernd zwischen Schulter und Hand; nicht rückwärts oder seitlich einknicken.
- Einen nach hinten gehenden Hilfsarm mit Schulter und Ellenbogen außen um den Rumpf führen. Erst entlang dieser Bahn allmählich strecken. Nicht die Hand geradlinig durch Brustkorb/Schulter ziehen oder nur Unterarm und Hand zum Endpunkt verdrehen. Hand-/Armwege auf Durchdringungen mit Rumpf und Beinen prüfen.
- Handgelenke beim Formen der Kugel entlang einer plausiblen Unterarmachse führen; Raum zwischen den Händen und organische Fingerkrümmung vorsehen. Beim Stoß kann eine bewusste Handflächenstellung mehr Handgelenkbeugung verlangen als beim Sammeln. Grenzen phasenspezifisch prüfen, nicht eine Winkelgrenze für alle Handposen erzwingen.
- Blickrichtung und Kopfposition unterscheiden: Ein ruhiger Blick erfordert keine starre Kopf-Weltposition. Hals und Kopf gleichen Körperdrehung innerhalb plausibler Gelenkstellungen aus. Den Schädel nicht durch vergrößerte lokale Knochenabstände seitlich/vorwärts zum Ziel ziehen. Eine kleine natürliche Mitbewegung des Kopfes mit dem Rumpf zulassen.
- Bei Schritten Hüfte und Körpergewicht mitführen. Knie folgen sinnvoll zur Fuß-/Zehenrichtung; keine seitliche Ausweichknickung als Ersatz für fehlende Beckenbewegung. Stützfüße während ihrer Kontaktphase fest halten. Schritte heben und wieder aufsetzen, statt die Füße über den Boden zu schleifen.
- Arm und Bein müssen nicht bei jeder Bewegung auf derselben Seite führen. Beim aktuellen einhändigen Orb-Stoß ist rechter Arm plus rechter Vorwärtsschritt ausdrücklich vereinbart; daraus keine Universalregel für andere Angriffe ableiten.

## Gelenkwinkel als grobe Entwurfshilfen

Die folgenden Werte stammen aus der Diskussion mit dem Nutzer und sind ungefähre, nicht anatomisch verifizierte Orientierungswerte. Keine universellen Rig-Grenzen daraus ableiten oder mehrere Gelenke gleichzeitig bis an diese Werte ausreizen. Neutralstellung und lokale Rig-Achsen vor einer technischen Begrenzung bestimmen. 0° Ellenbogenbeugung bedeutet gestreckt, unabhängig von einer T-Pose.

| Bewegung | Besprochene grobe Orientierung |
| --- | --- |
| Ellenbogen beugen | 0–145°; keine Rückwärtsbeugung für normale menschliche Animationen |
| Unterarm um Längsachse drehen | Je etwa 80–90° |
| Handgelenk nach oben/unten | Etwa 70° / 80° |
| Handgelenk seitlich | Etwa 15–20° / 30–40° |
| Arm nach vorne oder seitlich heben | Bis etwa 180° als gesamte Bewegung mit Schultergürtel; kein isolierter Oberarmwert |
| Arm hinter den Körper führen | Etwa 45–60°; für mehr Reichweite Körperkette beteiligen |
| Oberkörper drehen | Etwa 30–45° je Seite als Orientierung; mit Becken abgleichen |
| Kopf nach rechts/links drehen | Vom Nutzer etwa 80–85° je Seite geschätzt; keine Vorgabe für jede Figur |
| Becken im Stand drehen | Abhängig von Fußstellung, Gewicht und Ausgleichsbewegung |
| Knie beugen | Etwa 0–135° oder mehr; Bewegung und Rig berücksichtigen |
| Gestrecktes Knie seitlich verdrehen | Keine sichtbare Verdrehung als Ausgleich erzwingen |

## Sichtprüfung und technische Prüfung

Die Draufsicht ist ein fester Prüfschritt für räumliche Armwege, Schulter- und Beckendrehung, Fußstellung und nötiges Umsetzen. Front und Seite ergänzen sie: Ellenbogen-/Handgelenkstellung, Hals, Körperneigung und Gleichgewicht. Die Figur aus mehreren Richtungen ansehen; eine plausible Seitenansicht kann eine falsche Frontpose verdecken.

Nicht nur Schlüsselposen prüfen, sondern besonders Übergänge mit großer Richtungsänderung oder fast gestreckten Gelenken. Im aktuellen Orb-Clip waren Frames 28–35 kritisch. Nach einer Korrektur denselben Fehler aus derselben problematischen Ansicht erneut betrachten.

Technische Checks passend zur Änderung auswählen: stetige Rotation, erlaubte Beugeebene/-richtung, keine Überstreckung, plausible Knochenabstände, Fußkontakte, Boden, Durchdringungen und Hand-IK-Marker. Quaternion-Stetigkeit beweist keine anatomisch plausible Haltung; ein glatter falscher Gelenkbogen bleibt falsch. Nur geprüfte Eigenschaften als bestätigt melden. Aktuelle Validatoren prüfen keine vollständige Mesh-Kollision.

## Hände, Finger und Waffenausrichtung

Vor einer Griffkorrektur den tatsächlich gebundenen Clip, Skelett, lokale Knochenachsen, additive Ebenen und Waffenbefestigung prüfen. Handfläche, Fingergrundreihe und Daumenballen am sichtbaren Mesh beurteilen; Bone-Achsennamen allein belegen keine Griffausrichtung. Links/rechts und Ansicht ausdrücklich zuordnen.

- Handposition, Handflächenrichtung, Griffachse und Fingerkrümmung getrennt beurteilen. Eine passend positionierte Hand kann quer zum Griff stehen. Unterarmdrehung und Schultermitnahme nutzen, statt den Griff durch einen Handgelenkknick zu erzwingen.
- Vorhandene saubere Fingerpose als Ausgangspunkt verwenden. Finger nicht als identische starre Haken behandeln: Grund-, Mittel- und Endgelenke entlang ihrer tatsächlichen Beugeachsen abstimmen. Daumen separat zur Griffart beurteilen; seine Opposition nicht durch dieselbe Rotation wie bei den vier Fingern ersetzen. Keine universellen Fingerwinkel aus einzelnen Korrekturen ableiten.
- Nutzer-Waffendocks und bereits abgestimmte Daumen-/Handgelenkstellungen bei einer reinen Vier-Finger-Korrektur erhalten. Griff nur im beauftragten Umfang verschieben. Unterarmbefestigung eines Schilds ist nicht dasselbe wie ein Handgriff; Bogen-/Sehnen- und Abzugshand brauchen eigene Kontaktprüfung.
- Fingerkuppen, Handinnenfläche, Daumen, Griff, Parierstange, Schild und Sehne in Nahaufnahmen aus mehreren Richtungen prüfen. Durchdringung, schwebende Finger, umgeschlagene Gelenke und falsche Griffseite auch während Übergängen suchen. Ein Bones-Abstandscheck belegt keine Mesh-Kollisionsfreiheit.
- Automatisches Schließen nicht allein anhand eines Distanzminimums abnehmen. Die deformierende automatische Ritter-Griffschließung wurde verworfen; nicht erneut auf die abgestimmten Vorlagen anwenden. Bei neuen Griffen nur begrenzte, visuell kontrollierte Korrekturen aus einer sauberen Pose ableiten.
- Sichtbare Editor-Bone-Modifikationen sind nicht automatisch gespeicherte Animationstracks. Key-/Layerzustand prüfen, speichern und den tatsächlich gebundenen Clip erneut auswerten. Beim Backen bearbeiteter Tracks additive Doppelanwendung vermeiden; unbetroffene Finger-/Daumenlayer, Kurven und Körpertracks erhalten.

## Vorschau, Retargeting und Bewegung

Freigegebene Posen und Nutzer-Docks sichern und gezielt weiterverwenden. Idle/Prepare/Ready/Fight sind projektspezifische Zustände, keine universelle Ereignisfolge. Bei Standkorrekturen nicht automatisch Arme in Lauf-, Sprung- oder Fallanimationen einfrieren. Benötigte Griffüberlagerung getrennt vom ganzen Arm führen; Stand-zu-Bewegung und Rückkehr mit sichtbarer Waffe prüfen.

Bei Fußfehlern tatsächliche Fußpose und IK-Marker getrennt messen. Auch ein korrektes Mesh kann durch veraltete Marker/Postprocess verbogen werden. Handmarker in ihrer Hierarchie synchronisieren; Fußmarker gegen die tatsächlichen Füße prüfen. Nur nötige Marker ändern, wenn die zugrunde liegende Körperbewegung bereits stimmt.

Root-Translation, Beckenhöhe, Kapselbewegung und Root-Motion-Verbrauch getrennt prüfen. Vorschau ohne Gameplay-AnimBP belegt keine korrekte Spielpose. In-place-Umbau nur für den konkret vereinbarten Clip durchführen; die ausdrücklich verlangte Originalbahn der Ausweichrolle nicht pauschal entfernen. Doppelte Vorwärtsbewegung und Bodenhöhenwechsel im regulären Spielablauf prüfen.

## Effekte und spätere Feinabstimmung

Zunächst sind reine Animationsprototypen ohne Effekte erlaubt. Mit Zaubereffekten Release an die tatsächliche Hand-/Stabposition und den passenden Bewegungsmoment koppeln. Projektil darf weder vor dem Stoß verschwinden noch während des Flugs in der Hand stecken. Spawnpunkt, Release-Zeit, Projektiltempo, Castspeed und Rückkehr gemeinsam beurteilen. Kein Clip gilt allein wegen fehlender Effekte als misslungen; zusätzliche Skills/VFX nur im beauftragten Umfang bauen.

## Wissen fortschreiben

Nach gemeinsam besprochenen Ergebnissen diesen Skill gezielt verbessern: wiederverwendbare Regel in der Hauptdatei, konkrete Pose/Timing/Fehlerursache in der Referenz. Schätzwerte, Versuche und abgestimmte Ergebnisse kennzeichnen. Keine Regeln aus noch nicht erprobten Bewegungsarten erfinden. Wiederholungen und überholte Anweisungen ersetzen, statt widersprüchliche Regeln anzuhängen. Der Skill ist gespeichertes Projektwissen und muss bei späteren Arbeiten tatsächlich gelesen werden.
