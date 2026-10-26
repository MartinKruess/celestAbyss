# Charaktererstellung und Charakterauswahl

Stand: 25. Oktober 2026. Erste getrennte Erstellungsansicht nach Nutzerreferenz „character erstellung“; die ausgearbeitete Charakterauswahl nach „character-choise“ bleibt ein späterer Schritt.

Die Auswahl enthält nur bestehende Spielfiguren sowie Welt betreten, Aktualisieren, Löschen mit Bestätigung, Neuen Charakter erstellen und Abmelden. Name und Klassenwahl liegen ausschließlich in der eigenen Erstellungsansicht `/Game/UI/WBP_CharacterCreation` (native Basis `UCelestCharacterCreationWidget`). Der Ansichtswechsel ist lokal; der Account-/Dedicated-Ablauf bleibt erhalten.

Links stehen die drei unverändert übernommenen transparenten PNG-Symbole Human, Aurora und Umbra. Die Quelldateien liegen im Unreal-Projekt unter `UI/Icons/Races`, die importierten Texturen unter `Content/UI/Icons/Races`. In der Mitte erscheinen nach Rassenwahl nur passende, vom Backend angebotene Klassenschlüssel. Erst eine explizite Klassenwahl füllt rechts Name, Rolle, vorhandenen Schwerpunkt und Waffenhinweis. Die eigentliche Modell-/Ausrüstungsvorschau ist ausdrücklich ein Platzhalter; keine 3D-Figur, Kamera oder neue Spielmap wurde erzeugt. Die Klassenkarten haben vorerst Text/Monogramme, da keine einzelnen Klassenporträts vorliegen.

Der Namenseintrag verlangt nach Trimmen 3–32 Zeichen. Der Erstellen-Button ist ohne bestätigte Klasse, bei vollem Account oder während einer Anfrage gesperrt. Rassenwechsel löscht die bisherige Klassenwahl; Zurück navigiert ohne Erstellen. Fehler erhalten den Entwurf. Nach bestätigter Erstellung meldet das Flow-Subsystem `CharacterCreated` und die Oberfläche kehrt zur Auswahl der neuen Spielfigur zurück. Kein Rückschluss auf Erfolg nur aus einer geänderten Listenlänge. Servervalidierung und Accountzuordnung bleiben maßgeblich.

## Bewusst erhaltener Altstand

Der Nutzer hat die vorläufige Beibehaltung der aktuellen API-Zuordnungen bestätigt. Deshalb keine Migration von Klassen oder Rassen:

- `services/characterPolicy.js` bestimmt weiterhin erlaubte API-Schlüssel und deren Rassen.
- `scripts/exportCharacterCreationCatalog.js` erzeugt aus diesen Zuordnungen und den lokalen `data/class-templates.json`-Vorlagen die reine Anzeigemetadatei `CelestCreationCatalog.inl`. Nach Änderungen der Vorlagen/Policy erneut ausführen und neu bauen. Keine geheimen Daten enthalten.
- Von 13 aktuell angebotenen API-Schlüsseln haben 12 eine bestätigte Vorlage. `Knife` ist sichtbar, aber deaktiviert und wird nicht als Ritter oder Abenteurer umgedeutet.
- Rassenübergreifende Vorlagen für Ritter/Jäger ändern nicht stillschweigend den bisherigen Erstellungsvertrag. Jäger bleibt hier vorerst in der bisherigen Human-Zuordnung; Ritter wird ohne passenden API-Schlüssel nicht angeboten.
- Klassennamen und Beschreibungen folgen den vorhandenen Daten, nicht den abweichenden Beispielbeschriftungen im Bild. Keine neuen Balancingwerte, Startgegenstände oder Schwierigkeitsbewertungen erfunden.

## Prüfung

`unreal/BuildFrontendApi.ps1` baut das Plugin. `unreal/BuildCharacterCreation.py` importiert die drei Symbole und erstellt/aktualisiert die eigene Widget-Vorlage; Editor-Commandlet mit PythonScriptPlugin und EditorScriptingUtilities ausführen. Der Login-Generator bleibt davon getrennt.

Neun native Tests und 18 isolierte HTTP-Anfragen bestanden. Die neue UI-Prüfung deckt explizite Auswahl, Rassenwechsel, gesperrtes Knife, veraltete Karten, Accountlimit, Zurück, getrimmte Namen und doppeltes Absenden ab. Dabei werden keine echten Charaktere angelegt. Bestehende Login-/Passwort-/Dedicated-Prüfungen bleiben enthalten. Die gespeicherte Vorlage wurde mit 0 Fehlern und 0 Warnungen erneut geladen und kompiliert.

Sichtprüfung im echten Projekt: bestehender lokaler Testaccount über die normale Frontend-API angemeldet, vorhandene Charakterliste geladen, neue Erstellungsansicht geöffnet und Rassenfilter/Klassenkarten kontrolliert. Der echte Erstellen-Button wurde dabei nicht abgesendet; kein neuer Charakter und keine Charakterfortschritte verändert. Editor bleibt in der Erstellungsansicht geöffnet. Die automatische Testanmeldung war nur für diesen Editorstart über einen lokalen Testtreiber aktiviert, nicht als Projektfunktion gespeichert.

Die Erstellungsansicht nutzt den gesamten Viewport. Links stehen Rassen und Klassen; das Feld Charaktername endet bündig mit den Klassenkarten. Die rechte Vorschaufläche reicht über die gesamte Höhe. Beschreibung und Erstellen-Button liegen davor mit getrenntem Platz am unteren Rand. Ein eigener kompakter Lucide-Navigationspfeil führt zurück; Einleitungs- und neutrale Fußtexte entfallen. Fehlermeldungen bleiben sichtbar.

Layout-Nacharbeit: größere Überschrift über der linken Gesamtspalte, Rassensymbole mit gleichmäßigem Raum oberhalb/zwischen/unterhalb, breite Klassenzeilen mit gleichmäßiger Höhenverteilung. Charaktername hat eine größere Beschriftung und mindestens 48 Slate-Einheiten Feldhöhe. Zurück nutzt nach der letzten Korrektur einen eigenen Button mit transparentem Pfeilbild (64 × 64 Slate-Einheiten) ohne Rahmen, zusätzliche Innenabstände oder Skalierung. Ein temporärer Gladiator-Beschreibungstext (unter 300 Zeichen) dient der Layoutbeurteilung und ändert keine Klassendaten.

Der Beschreibungstext ist auf 700 Slate-Einheiten Umbruchbreite begrenzt und mit 14 Punkt gesetzt; er bleibt über dem getrennten Erstellen-Button. Neun native Tests/18 isolierte HTTP-Anfragen bestanden; Layout, Rassenverteilung und größerer Pfeil wurden im laufenden Editor geprüft. Lokaler Unreal-Commit: 2e77c0a.

Human bietet auf ausdrücklichen Nutzerwunsch zusätzlich Adventurer / Abenteurer an. Die API-Policy und der generierte Frontendkatalog sind erweitert; alle anderen Zuordnungen bleiben erhalten. Die Erstellung verknüpft Adventurer mit den bestehenden Skill-Dokumenten unter dem Altlabel Abenteuer. Werteprofil Version 2 und 31 Skill-Dokumente wurden in der lokalen Datenbank rein lesend geprüft. 16 gezielte Backendtests und neun native Frontendtests (18 isolierte HTTP-Anfragen) bestanden.

Die Rassensymbole bleiben bis zur gemeinsamen endgültigen Gestaltung unverändert. Sie sind eigene Choice Buttons und verwenden technisch nicht das Action-Button-Widget. Neun native Tests mit 18 isolierten HTTP-Anfragen bestanden auch mit dem eigenständigen Zurück-Button.

Alle Rassen reservieren mindestens fünf feste Klassenzeilen. Fehlende Klassen (aktuell die fünfte bei Aurora und Umbra) sind unsichtbare Spacer mit erhaltener Layoutgröße, keine Buttons und keine Hoverziele. Dadurch ändern sich Zeilenpositionen beim Rassenwechsel nicht. Neun Frontendtests mit 18 isolierten HTTP-Anfragen bestanden.

Login, Auswahl und Erstellung laufen nun auf der eigenen leeren Menü-Map L_Frontend. Die Charakterauswahl nutzt Karten statt Dropdown; die Erstellungsansicht bleibt getrennt. Details und Entwicklungsstarter: frontend-level.md.
