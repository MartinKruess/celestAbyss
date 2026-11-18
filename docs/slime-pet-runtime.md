# Slime-Varianten im Spiel

Die freigegebenen Materialien liegen unter `/Game/Creatures/Slimes/Pets` und werden ausschließlich von gezähmten Slimes verwendet. Normale wilde Slimes behalten ihre bisherigen gesichtslosen Prototype-Materialien. Die Produktionsassets hängen nicht von der Vergleichsmap oder deren Materialien ab.

Das Gesicht sitzt im lokalen Körpermaterial: unter Level 10 unsichtbar, ab Level 10 sichtbar. Es übernimmt Körperbewegung, Verformung und das bestehende Wachstum auf Level 10 und 40. Ein zusätzlicher replizierter Bytewert überträgt nur den bestätigten Gesichtsausdruck. Zeitgeber und Futterzähler werden nicht zusätzlich repliziert.

- Neutral: freundlich.
- Kampf und Annäherung an ein gültiges Kampfziel: kämpferisch; die Metallform bildet ihre Kopfplatten aus und wird etwas glänzender.
- Bestätigtes Füttern oder tatsächlicher Levelaufstieg: kurz glücklich.
- Abgelehntes falsches Futter: kurz unbehaglich, ohne Verbrauch oder Änderung des Hungerfortschritts. Kampf hat Vorrang.

Gift verwendet die bestätigte HSV-Farbentwicklung einschließlich der Zwischenstufen 5–24, acht dunkler Pigmentvolumen und bis zu 30 räumlich verteilten Luftblasen. Die Wasser-/Beeren-Endform besitzt 30 Luftblasen. Metall übernimmt die dunkle Stahloberfläche, flachere Ruheform und geringere lokale Angriffsdelle. Die beobachtete endgültige Entwicklung löst ein Zusammenziehen und Ausdehnen aus; erneutes Beschwören spielt die Entwicklung nicht erneut ab.

Die Hungerzeit bleibt eine Stunde beschworener Onlinezeit. Gespeicherte Fütterungen, Entwicklungsrichtung, Vertrauen und Level werden nicht migriert oder zurückgesetzt. Neue Gift-/Wasserattacken und ein Vergiftungs-/Gegengiftsystem für Pets gehören nicht zu diesem optischen Einbau; ein anhaltend kranker Gesichtsausdruck braucht später einen tatsächlich vorhandenen Statuszustand.

`BuildSlimePetAssets.py` exportiert die freigegebenen Entwürfe. `VerifySlimePetAssets.py` prüft sie in einem frischen rendernden Editor und erstellt Vergleichsbilder ohne die Map zu speichern. Release-Hashes und Plugin-Installer berücksichtigen alle zehn neuen Assets.

Geprüft am 18.11.2026: finaler Development-Build, `Celest.InventorySlice.Core` einschließlich Varianten-, Gesichts-, Level-10/40-, Metallplatten- und Reaktionstests; alle 41 Combat-Reuse-Gruppen einschließlich der Replikationsverträge und aller 13 Klassenkataloge; 14 Frontendtests mit 29 isolierten HTTP-Anfragen. Frischer rendernder Editor: alle fünf Produktionsmaterialien mit positiven Shaderstatistiken, zehn Assets ohne Lookdev-Abhängigkeiten und fünf gesichtete Vergleichsbilder. Keine abschließenden Material-Compilefehler. GPU-Kosten und ein gepackter Spielbuild sind damit nicht gemessen.

Die Installation ins eigentliche Spielprojekt wurde über Release-Hashes geprüft und vorher gesichert. Der normale Dedicated-Beitritt mit Dieter wurde mit geladenem Pawn, 26 Werten, vollständigen 32 Skills und sichtbarem HUD durchgeführt. Der Client erhielt `MI_Pet_Poison`, `FaceVisible=1`, freundlichen Ausdruck, `TransitionChroma=1`, Fortschritt 0,49, vier Pigmentvolumen und 17 Luftblasen. Das entspricht den tatsächlich gespeicherten 13 Giftfütterungen von Slimie (Level 12). Der Server meldet das normale Hungerintervall 3.600.000 ms. Keine Fütterung oder Fortschrittsänderung wurde für diese Prüfung künstlich ausgelöst.

Bekannter Backend-Integrationsstand vor dieser Arbeit: 763/765 Tests; bestehende Fehler bei Butcher-Skill 14 (`skillTree.test.js`) und Schmetterschlag (`timedDamageSimulation.test.js`). Diese unveränderte Backend-Suite wurde für den optischen Einbau nicht erneut ausgeführt.
