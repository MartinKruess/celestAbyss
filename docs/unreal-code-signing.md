# Automatische Codesignierung für Unreal

`unreal/BuildFrontendApi.ps1` signiert automatisch, wenn `Signing.local.json` vorhanden ist oder eine Konfiguration explizit angegeben wird. `-RequireSigning` erzwingt eine Signieridentität. In diesen Fällen werden Signierdaten vor dem Kompilieren geprüft; anschließend sind SHA-256, RFC-3161-Zeitstempel und Signaturprüfung verpflichtend. Fehler brechen den Build ab. Ohne konfigurierte Identität und ohne Signierpflicht sind normale lokale Entwicklungsbuilds unsigniert möglich. Das verändert oder umgeht keine Windows-App-Control-Richtlinie.

## Voraussetzung auf diesem Rechner

Am 27. Oktober 2026 ist Smart App Control aktiv (`VerifiedAndReputablePolicyState = 1`). Windows Code Integrity verweigert die neue unsignierte Plugin-DLL mit 4551, Ereignissen 3033/3077 und Richtlinie `{0283ac0f-fff1-49ae-ada1-8a933130cad6}`. In `CurrentUser/My` und `LocalMachine/My` wurde kein Codesignatur-Zertifikat gefunden.

Benötigt wird ein von einem anerkannten Anbieter ausgestelltes Codesignatur-Zertifikat mit zugänglichem privaten Schlüssel. Ein selbst erstelltes Zertifikat löst die Smart-App-Control-Anforderung nicht. Diese Integration erstellt keine Zertifikate, installiert keine Vertrauensanker und verändert keine Windows-Schutzrichtlinien. Ein Hardwaretoken kann je nach Anbieter eine manuelle PIN-Freigabe verlangen. Zugangsdaten und private Schlüssel gehören nicht ins Repository oder in die Konfigurationsdatei.

## Einmalige Konfiguration mit vorhandenem Zertifikat

1. Das vom Anbieter eingerichtete Zertifikat muss im Windows-Zertifikatspeicher `CurrentUser/My` oder `LocalMachine/My` auswählbar sein. Bei einem Cloud-Signierdienst zuerst dessen konkrete Anbindung klären; diese Implementierung verwendet einen Windows-Zertifikatsspeicher, keinen beliebigen Cloud-Dienst.
2. `unreal/Signing.example.json` nach `unreal/Signing.local.json` kopieren. Die lokale Datei ist Git-ignoriert.
3. `certificateThumbprint` durch den Fingerabdruck des Codesignatur-Zertifikats ersetzen; `certificateStore` auswählen. `timestampUrl` muss die RFC-3161-Adresse des Anbieters sein. Die Beispieldatei verwendet die in Microsofts SignTool-Dokumentation genannte DigiCert-Adresse. `signToolPath` leer lassen für das neueste installierte Windows-SDK-x64-SignTool oder den vollständigen Pfad angeben.

Der SHA-1-Fingerabdruck wählt nur das konkrete Zertifikat aus; die Datei und der Zeitstempel werden mit SHA-256 signiert.

```powershell
# Konfiguration/Zertifikat vorab prüfen, ohne die DLL zu verändern:
.\unreal\SignFrontendApi.ps1 -CheckOnly

# Normaler Build: mit Konfiguration automatisch signieren, sonst lokal unsigniert:
.\unreal\BuildFrontendApi.ps1

# Bereits gebaute DLL mit der konfigurierten Identität signieren:
.\unreal\SignFrontendApi.ps1

# Vorhandene Signatur erneut prüfen, ohne die DLL zu verändern:
.\unreal\SignFrontendApi.ps1 -VerifyOnly
```

Eine alternative lokale Konfiguration lässt sich mit `BuildFrontendApi.ps1 -SigningConfig <Pfad>` beziehungsweise `SignFrontendApi.ps1 -ConfigPath <Pfad>` auswählen. Die normalen Buildaufrufe verwenden automatisch `Signing.local.json`, falls vorhanden. Mit `BuildFrontendApi.ps1 -RequireSigning` ist ein fehlendes Zertifikat ein Fehler.

`unreal/TestFrontendSigning.ps1` prüft ohne Signierschlüssel zehn Fälle: Konfigurationsfehler, erforderliche Signierung stoppt vor dem Compiler und lokaler Entwicklungsbuild ohne Signierkonfiguration startet den Testcompiler. Diese Prüfungen sind bestanden; sie verändern weder Zertifikatsspeicher noch die vorbereitete DLL und ersetzen keine erfolgreiche echte Signierung.

## Prüfung und Installation

SignTool prüft die Authenticode-Signatur mit `/pa /all /tw`; zusätzlich müssen Windows-Status `Valid`, der gewählte Signierer und ein Zeitstempel vorliegen. Erst danach entsteht neben der DLL eine `.signing.json`-Datei mit SHA-256-Hash, Signierer und Prüfzeit. Diese Datei enthält keine Schlüssel und ersetzt die Signaturprüfung nicht.

Eine gültige Authenticode-Signatur allein garantiert keine Zulassung durch jede aktive App-Control-Richtlinie. Anschließend `unreal/TestInventorySlice.ps1` und `unreal/TestFrontendApi.ps1` regulär ausführen. Erst nach bestandenem tatsächlichem Laden und Tests installieren. Beim Kopieren muss die bereits signierte DLL bytegleich erhalten bleiben; nicht danach neu linken oder bearbeiten. Die Engine-Binärdateien und die Projekt-/Charakterdaten werden durch diesen Ablauf nicht signiert oder verändert.

Aktueller Status: Optionale Build-Anbindung implementiert; der Nutzer hat bestätigt, dass noch kein Zertifikat und kein eingerichteter Signierdienst vorhanden sind, und eine kostenpflichtige Beschaffung ausdrücklich abgelehnt. Kein Zertifikat gekauft oder Signierdienst abonniert. Nach eigener Änderung der Windows-Einstellung durch den Nutzer wurde die vorbereitete unsignierte DLL am 27. Oktober regulär geladen: Mengenprüfung sowie 14 native Regressionstests und 22 isolierte HTTP-Prüfungen bestanden. Der 600/250/260-Manatrank-Test ist mit Sicherung installiert; Dedicated und Editor wurden neu gestartet. Eine tatsächliche Codesignierung ist weiterhin nicht eingerichtet oder nachgewiesen und für diesen lokalen Test nicht erforderlich.

Quellen: [Microsoft: Signieren für Smart App Control](https://learn.microsoft.com/en-us/windows/apps/develop/smart-app-control/code-signing-for-smart-app-control), [Microsoft: SignTool](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool).
