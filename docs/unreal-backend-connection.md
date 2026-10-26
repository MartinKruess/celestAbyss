# Erste Unreal-Backend-Verbindung

Stand: 25. Oktober 2026.

## Projekt und Ablauf

Unreal-Projekt: `E:\CelestAbyss_UE\CelestAbyss\CelestAbyss.uproject` (UE 5.8).

`/Game/Backend/BP_BackendConnection` ist ein eigener Actor-Blueprint und als `BackendConnection` in `/Game/ThirdPerson/Lvl_ThirdPerson` platziert. Bei BeginPlay sendet er einmal GET an `BackendBaseUrl + /health/ready`. Die Instanzvariable `BackendBaseUrl` ist im Details-Fenster editierbar; Standard: `http://127.0.0.1:5600` (ohne abschließenden Slash).

Die Antwort wird als JSON eingelesen und das String-Feld `status` geprüft. Nur `ready` erzeugt die grüne Meldung „Backend erreichbar und bereit.“. Verbindungsfehler, ungültiges JSON/fehlendes Statusfeld und ein anderer Status erzeugen unterschiedliche rote Meldungen. Die Meldungen erscheinen für 30 Sekunden im Spiel und zusätzlich im Output-Log unter `LogBlueprintUserMessages`. Print String ist eine Entwicklungsanzeige, keine Benutzeroberfläche für Shipping-Builds.

Der vorhandene Backend-Endpunkt bestätigt mit HTTP 200 und `{"status":"ready"}` eine aktive MongoDB-Verbindung; bei fehlender Bereitschaft antwortet er mit HTTP 503 und `{"status":"unavailable"}`. Dafür wurde kein Backend-Code geändert. Das Unreal-HTTP-Plugin stellt hier keinen HTTP-Statuscode bereit: Die Prüfung nutzt Transporterfolg und JSON-Status.

## Erneut starten

1. Im Backend-Verzeichnis `npm start` ausführen. Vorhandene lokale `.env` verwenden; keine Zugangsdaten in Unreal kopieren.
2. Unreal-Projekt öffnen und im Standardlevel Play drücken.
3. Oben links muss die grüne Bereitschaftsmeldung erscheinen. Nach Stop und erneutem Play wird die Anfrage wiederholt.

`127.0.0.1` gilt für Editor und Backend auf demselben Rechner. Auf anderen Rechnern muss die URL angepasst werden.

Aktiviert wurden die mitgelieferten Plugins `HttpBlueprint`, `EditorToolset` und `PythonScriptPlugin`; `ModelContextProtocol` war bereits aktiv. Die ursprüngliche Projektdatei ist als `CelestAbyss.uproject.before-http.bak` gesichert. MCP ist unabhängig von der Spiel-REST-Verbindung. Der Editor wurde mit `-ModelContextProtocolStartServer` neu gestartet.

## Geprüft im laufenden Unreal-Spiel

- Blueprint kompiliert mit `warnings_as_errors=True` ohne Fehler oder Warnungen.
- Echtes lokales Backend: Bereitschaftsantwort erkannt; grüne Anzeige im Editorfenster visuell bestätigt.
- Temporäre Actor-URL `http://127.0.0.1:1`: Netzwerkfehler `ConnectionError` korrekt gemeldet.
- Temporäre Actor-URL mit falschem Pfad: HTML-Fehlerantwort wird als ungültige Statusantwort erkannt.
- Anschließend Blueprint-Standard und platzierte Instanz wieder auf `http://127.0.0.1:5600` gesetzt, Erfolg erneut geprüft und Assets einschließlich des extern gespeicherten Actors gesichert.

Noch kein Login, kein Polling, keine automatische Wiederholung und keine zusätzlichen Datenbank-Schreibzugriffe durch diese Statusabfrage. Die Anfrage läuft asynchron mit den Standard-HTTP-Zeitlimits der Engine.
