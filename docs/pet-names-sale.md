# Pet-Namen und Händlerverkauf

Die neutrale Grundform heißt Slime. Die unveränderte technische Variante
`world-blue-slime` bleibt für vorhandene Pets, Futterzähler und Karten erhalten.
Evolution 1 heißt Blauer Schleim / Blue Slime, Evolution 2 Eisen-Slime / Iron
Slime und Evolution 3 Gift-Slime / Poison Slime. Eigene Petnamen bleiben erhalten.

`data/creatures/slime-forms.json` enthält die deutschen und englischen Namen und
Beschreibungen. `scripts/buildCompanionCatalog.js` validiert beide Sprachen und
generiert die lokale Unreal-Tabelle `CelestSlimeForms.inl`. Name und Beschreibung
sind mit Sprachkennung `de` oder `en` abfragbar. Die derzeit deutsche Pet-Oberfläche
verwendet die deutsche Fassung; dies baut keinen allgemeinen Sprachumschalter
für die übrige Spieloberfläche. Die Beschreibungen verraten keine Futterrezepte.

Alle derzeit gezähmten Petarten bringen beim Händler 2.000 Gold. Das gilt auch
für alle drei Slime-Entwicklungen. Die Inventarkarte stellt das konkrete Pet dar;
der Händler zeigt dessen eigenen Namen und Porträt. Zum Verkauf muss es im
Inventar liegen, also zuvor aus der Formation genommen werden. Direkt aus der
Formation, beschworen oder aus dem Lager lässt es sich nicht verkaufen.

Der Dedicated prüft Händlerreichweite und Inventarrevision wie bei anderen
Verkäufen. Petdatensatz, Inventareintrag und Gold werden atomar geändert.
Ungültige Mengen, fehlender Besitz und Goldüberlauf verwerfen die ganze Aktion;
ein wiederholter Verkauf schreibt kein weiteres Gold gut. Der normale
Speicherpfad übernimmt den vollständigen bestätigten Zustand. Kein Auktionshaus
und kein Handelswert für Verkäufe an Spieler werden damit eingeführt.

Prüfstand 19.11.2026: Unreal-Editor-Build, nativer InventorySlice-Test mit
Slime- und Wolfverkauf, alle 41 CombatReuse-Gruppen sowie 14 native
Frontend-Tests/29 isolierte HTTP-Anfragen bestanden. Die zehn gezielten
Backend-Prüfungen inklusive vollständigem Zustand nach Verkauf sind grün.
Die Backend-Gesamtsuite ergab 765/767; die zwei bestehenden Fehler betreffen
Butcher-Skill 14 und Schmetterschlag. Der danach ergänzte zusätzliche
Persistenzfall wurde in der gezielten Zehnergruppe ausgeführt.

Es wurden keine replizierten Structfelder und keine Charakterinitialisierung
geändert. Verkauf eines echten Spieler-Pets wird zur Prüfung nicht ausgelöst;
das zahlt und entfernt ausschließlich der isolierte native Test. Der geöffnete
Spielclient verwendete zunächst weiter den vorherigen Modulstand.

Aktivierung am 19.11.2026 nach freigegebenem Neustart: keine aktive Spielsession
vor dem Stoppen, 33 geänderte Dateien mit Hashprüfung installiert, Backend und
Dedicated neu gestartet. Dieter ist regulär mit Pawn, Werten, vollständigem
32er-Skillkatalog und HUD beigetreten. Der geladene Laufzeitkatalog bestätigt
2.000 Gold Verkaufswert für beide Petarten. Eigene Pets wurden nicht verkauft.
Der Live-Nachweis liegt in `output/slime-portraits/activation.json`.
