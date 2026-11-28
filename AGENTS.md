# Projektspezifische Skills

## Git-Workflow

`dev` ist der gemeinsame Integrationsbranch. Neue Arbeiten beginnen auf einem
funktionsbezogenen Branch `codex/feature-<thema>` auf Basis des aktuellen `dev`.
Abgeschlossene Änderungen gezielt committen, prüfen und nach `dev` integrieren.
Offene Arbeiten anderer Features separat sichern und aus dem Merge heraushalten.
Vorhandene Testfehler beim Integrationsstand ausdrücklich dokumentieren.

## Skillbilder: verbindlicher Bestand

Für die Frage „Welche Skillbilder sind vorhanden/fehlen?“ zählt ausschließlich
der tatsächliche Ordner `/Game/UI/Icons/Skills/Assigned` im eigentlichen
Unreal-Spielprojekt mit der passenden Laufzeitzuordnung nach Skillnummer.
Quell-PNGs, Entwürfe, Alternativen und vorbereitete Importe außerhalb dieses
Ordners nicht als installiert zählen. Alle behaltenen Skill-Einzelbilder gehören
in diesen einen Unreal-Ordner, auch ältere Bilder. Ausgewählte Bilder heißen
`T_Skill_###`; ältere aktuelle Bilder erhalten zusätzlich `_Old`. Behaltene
Varianten/ungeklärte Bilder heißen `T_SkillRef_..._V`, ältere Referenzen
`T_SkillRef_..._Old` und erhöhen nicht die Anzahl belegter Skillnummern. Ältere,
bereits eindeutig zugeordnete Bilder zählen als vorhanden; Überarbeitungsbedarf
separat in `SkillImages/ueberarbeitung.md` führen. Vor jeder Bestandsauskunft
`python scripts/skillImageRegistry.py --refresh-sources` ausführen und die einzige
Bestandsliste `SkillImages/Listen/skillbilder.txt` verwenden. Die früheren vier
Teillisten sind durch Verweise ersetzt. `SkillImages/registry.json` ist die interne
Import- und Entscheidungsverwaltung; andere JSON-Ansichten sind generiert.
Nicht installierte Bilder zunächst auf vorhandene Quellen/Entscheidungen prüfen,
bevor vom Nutzer ein neues Bild oder erneuter Upload verlangt wird. Die persönliche
Download-Sortierung einschließlich `linked` nicht verändern.

Für spätere Animationsarbeiten dasselbe Bestandsprinzip anwenden: ein verbindlicher
Asset-Bestand, explizite Skillzuordnung, vorhandene ältere Fassungen zählen als
vorhanden, Überarbeitung getrennt dokumentieren. Vorhanden, zugeordnet und im Spiel
eingebunden getrennt prüfen; getroffene Entscheidungen nicht allein wegen eines
fehlenden Listenvermerks erneut zur Ausarbeitung stellen. Das beauftragt keine
Änderung bestehender Animationsassets; bei konkreten Arbeiten den Animations-Skill lesen.

## Waffen und Spielskills

Bei neuen Waffenfamilien, Kampffähigkeiten oder Klassenanbindungen den [Waffen-/Spielskill-Workflow](.agents/skills/weapon-skill-development/SKILL.md) lesen und anwenden. Bei zugehörigen Animationen zusätzlich den Animations-Skill verwenden. Reine Entwürfe beauftragen keine Balance-, Persistenz- oder Assetänderungen außerhalb ihres Umfangs.

In klassenbezogenen Effektgalerien die gemeinsamen Standard-Begleiter-Skills
Tamen (133), Beschwören (136) und Zurückrufen (137) auslassen. Die gemeinsame
Ausschlussliste steht in `unreal/ClassEffectReview.py`. Gezielt benötigte
Begleiter-Prüfungen in den eigenen Vorschauen durchführen. Klasseneigene Skills
wie Naturgeist bleiben Teil ihrer Klassengalerie.

## Körperzonen und Trefferbilder

Bei neuen oder überarbeiteten Gegnern, Angriffen und Treffereffekten die
Körperzonen mitdenken, besonders bei großen, langen und nicht humanoiden
Kreaturen. Zonen nach der Anatomie des Modells wählen. Welche Zone ein
Angriff erreicht, ergibt sich aus seiner Reichweite, Richtung und Fläche
sowie aus der aktuellen Pose des Gegners. Bei einem stehenden großen Drachen
kann der Nahkampf etwa Beine, Füße und Schwanz erreichen, während Fernangriffe
auch höher liegende Zonen wie die Schulter erreichen können. Knien, ein
Zusammenbruch oder Einrollen können andere Zonen erreichbar machen.

Treffereffekte an der tatsächlich erreichten Stelle zeigen. Flächeneffekte
können mehrere überlappende Zonen derselben Kreatur sichtbar treffen.
Körperzonen legen die Position der Darstellung fest. Schadenshöhe und
Trefferanzahl folgen weiterhin den Regeln des Skills. Bei der Sichtprüfung
großer Gegner auch einen Treffer abseits des Kopfes prüfen.

## Animationen

Bei Arbeiten an Charakteranimationen, Posen, Bewegungsbahnen, Retargeting oder der Abstimmung von Animation und Zaubereffekt zuerst [den Animations-Skill](.agents/skills/character-animation/SKILL.md) lesen und anwenden.

Der Skill enthält die gemeinsam erarbeiteten Bewegungsregeln und den aktuellen Erfahrungsschatz dieses Projekts. Er wird nach tatsächlich durchgeführten und besprochenen Animationsarbeiten gezielt erweitert. Seine Beispiele umfassen humanoide Zauberbewegungen, Waffenhaltungen, Fingerkorrekturen und einzelne Bewegungsanbindungen; daraus keine fertigen Regeln für neue Rollen, Saltos, Sprünge oder andere Körperformen ableiten.

Eine allgemeine Diskussion über Animationen allein beauftragt keine Änderung an Assets. Bereits abgestimmte Animationen und Teilabschnitte bei neuen Entwürfen erhalten.

Bei Zauberpräsentationen den Aufbau am Caster während der effektiven Cast-Zeit
zeigen. Freigabe, Wurfbewegung und Ausklang davon getrennt abstimmen. Bei
verfolgenden Projektilen die Darstellung an ihren tatsächlichen Flug und den
bestätigten Kontakt binden. Der Abstand zum Ziel und dessen Bewegung bestimmen
die Flugzeit.

## Dedicated Server und Clientreplikation

Mit „serverseitiger Kampfausführung“ ist der Unreal Dedicated Server gemeint, nicht der Backend-Node-Server. Der Dedicated entscheidet verbindlich über Treffer, Schaden, Heilung, Statuswirkungen, Zielauswahl, Ressourcen und Cooldowns. Das Backend verwaltet Definitionen und Persistenz; der Client übermittelt Eingaben und stellt den bestätigten Spielzustand dar. Vorhandene Clientvorhersage darf diese Zuständigkeit nicht ersetzen.

Neue Skill- und Kampffelder standardmäßig als reine Ausführungsdaten auf dem Dedicated behandeln. In replizierten Structs solche Felder ausdrücklich von der Replikation ausschließen (bei FCelestProjectileRank: UPROPERTY(NotReplicated)). Die vollständigen Berechnungsdaten und Regeln müssen dem Dedicated weiterhin zur Verfügung stehen.

Ein Feld nur dann an den Client replizieren, wenn ein konkreter Clientverbraucher für Eingabe, Vorhersage oder Anzeige benannt werden kann. Dafür die kleinste benötigte Darstellung übertragen: beispielsweise Ergebniszustände, aktuelle Werte, Laufzeiten oder aufbereitete Tooltipdaten statt sämtlicher Ausführungswerte aller Skillstufen. Neue Mechaniken dürfen nicht automatisch den gesamten Katalog als replizierte Ausführungsdaten vergrößern.

Bei Änderungen an replizierten Skillstructs die vollständige Feldliste gegen den Replikationsvertrag prüfen. Für FCelestProjectileRank besteht dafür bereits eine Reflection-Regression in Private/Tests/CelestDebuffTests.cpp; neue Felder müssen ausdrücklich zugeordnet werden. Ein größeres Paketlimit ersetzt diese Prüfung nicht.

Die Kataloggröße für alle Klassen prüfen, nicht nur für den zuletzt gestarteten Charakter. Die native Gruppe Celest.Skills.Stealth serialisiert dafür die vollständigen 13 Klassenkataloge mit Unreals FRepLayout und verlangt unter 48.000 Byte je Katalog als Reserve für den übrigen PlayerState. Reflection-Prüfungen decken auch MovementBuffRank und Dedicated-only-Katalogfelder ab. Der normale Charakterbeitritt bleibt zusätzlich erforderlich.

Nach Änderungen an Replikation oder Charakterinitialisierung reicht ein erfolgreicher Build, ein offener Serverport oder die Charakterauswahl nicht als Abschlussnachweis. Den normalen Charakterbeitritt zum Dedicated prüfen, einschließlich geladenem Charakter, Werten, Skillkatalog und HUD. Nicht durchgeführte Live-Prüfungen ausdrücklich als offen nennen.
