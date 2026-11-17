# Verbindlicher Bestand: Unreal Assigned

**Maßgeblich für „Bild vorhanden“ ist der tatsächliche Unreal-Ordner
`/Game/UI/Icons/Skills/Assigned` samt Laufzeitzuordnung. Einzige Bestandsliste:
`Listen/skillbilder.txt`.** Alle älteren Teillisten verweisen darauf.

`registry.json` dient intern zur Importverwaltung und zum Erhalt getroffener
Entscheidungen. Seine Quell- oder Auswahlzahlen sind nicht die installierte
Abdeckung. Die zusätzliche Sichtprüfung von Quellen kann über `status.html`
erfolgen. Sie enthält jeden
aktuellen Skill genau einmal, einschließlich Nummer, Name, Kategorie,
Klassenzuordnung, Bildvorschauen und Installationsstand.

## Bedeutung der Zustände

- **Installiert:** Ausgewähltes Bild, installierte Asset-Datei, Quellprüfsumme und
  Laufzeitzuordnung stimmen mit dem Installationsnachweis überein. Ein nativer
  Ladetest und eine Sichtprüfung sind getrennte Nachweise.
- **Import offen:** Auswahl ist entschieden; das Bild muss nicht erneut erstellt
  oder hochgeladen werden. Installation im eigentlichen Unreal-Projekt fehlt.
- **Bild vorhanden / Auswahl abgleichen:** Ältere Zuordnung, Vorlage, Alternative,
  Kandidat oder ausdrücklicher Hinweis des Nutzers liegt vor. Das ist keine
  Behauptung, dass dieses Bild bereits fertig freigegeben oder installiert ist.
- **Zuordnung ungeklärt:** Noch keine aufgelöste Zuordnung. Das ist **kein Nachweis**,
  dass die Datei fehlt oder neu erstellt werden muss.
- **Ausdrücklich als fehlend bestätigt:** Nur nach entsprechender Prüfung und
  expliziter Entscheidung `explicitlyMissing: true`. Keine Ableitung allein aus
  einem fehlenden Registereintrag oder Unreal-Asset.

## Dateien und Ordner

- `Skills/`: Behaltene Originaldateien der ausgewählten Bilder, nach Skillnummer.
- `Unzugeordnet/`: Behaltene Kandidaten und Alternativen; ein Dateipfad allein
  legt keinen Status fest. Maßgeblich ist das Register.
- `Quellen/` und die alten `unreal/UI/Icons/Skills/SpellSet*`-Dateien: Historische
  Quellen und Entwürfe. Sie bleiben erhalten und sind im Register referenziert.
- Downloads und `linked` sind die persönliche Sortierung des Nutzers. Sie werden
  nur gelesen; weder verschoben noch umbenannt oder gelöscht.
- Gleiche Bildinhalte werden über SHA256 als ein Bild mit mehreren Fundorten
  erfasst. Ein neuer Dateiname erzeugt keine neue Bildentscheidung.
- Unreal `/Game/UI/Icons/Skills/Assigned`: Gemeinsamer Ist-Bestand aller behaltenen
  Skill-Einzelbilder, einschließlich älterer Fassungen, Alternativen und ungeklärter
  Kandidaten. `T_Skill_###` bezeichnet die **Skillnummer**, nicht die Bildnummer,
  und ist die aktuelle Auswahl. Suffix `_Old` kennzeichnet überarbeitungsbedürftige
  ältere Bilder, auch wenn sie aktuell verwendet werden. `T_SkillRef_###_..._V`
  kennzeichnet weitere Varianten und Kandidaten; ältere Referenzen enden auf `_Old`;
  Nummer 000 bedeutet ungeklärte Skillzuordnung. Sie sind vorhanden, erhöhen aber
  nicht die Abdeckung durch eindeutig zugeordnete Skills. Ganze Quell-Sammelbögen,
  Animationsreferenzen und bereits verworfene Bilder sind keine Skill-Einzelbilder.
  Überarbeitungsbedarf steht separat in `ueberarbeitung.md`.

Die getrennten Original- und Unreal-Dateien sind technisch erforderlich. Sie
sind keine unabhängigen Sammlungen mit eigenen Entscheidungen.

## Aktualisierung

```powershell
python scripts/skillImageRegistry.py --refresh-sources
```

Dieser Befehl prüft alle behaltenen Bilddateien, erfasst die bekannten Quellordner
einschließlich Unterordnern, erzeugt den Unreal-Export und gleicht die installierten
Dateien ab. Er beendet oder verändert keinen geöffneten Unreal-Editor.

Er erzeugt `status.html`, `status.json`, `Listen/status-aller-skills.txt`, die
übrigen Listen, `skill-image-index.json`, `assignment-decisions.json`,
`Unzugeordnet/inventory.json`, `image-availability-corrections.json`,
`unreal-image-audit.json` und den vorbereiteten Unreal-Export. Diese Dateien nicht
als unabhängige Quellen bearbeiten. Ältere Migrationsskripte dürfen keine
bestätigten Entscheidungen zurücksetzen.

Der einmalige Umzug aus den bisherigen Dateien wurde mit
`python scripts/skillImageRegistry.py --migrate --refresh-sources` durchgeführt.
Er lässt sich bei vorhandenem Register absichtlich nicht wiederholen.

Installation und nativer Ladetest laufen separat über
`unreal/UpdateAssignedSkillIcons.ps1`. Der Installer verlangt einen geschlossenen
Editor. Offene Installationen bleiben bis dahin sichtbar und werden nicht als
installiert gemeldet.

Eine ausdrücklich beschlossene Auswahl wird über denselben Einstieg erfasst:

```powershell
python scripts/skillImageRegistry.py --select 123 "C:/Pfad/zum/Original.png" --reason "Konkrete bestätigte Nutzerentscheidung" --refresh-sources
```

Der Befehl erkennt bereits erfasste Bildinhalte wieder, behält eine bisherige
Auswahl als Alternative und erzeugt alle abgeleiteten Sichten neu. Niemals allein
aufgrund eines passenden Dateinamens ausführen.

**Vor einer Auskunft „Welche Bilder fehlen?“ zuerst diesen Abgleich ausführen.**
Alle Kategorien und Skills ohne Klassenzuordnung einbeziehen. Vorhandene Bilder,
ungeklärte Auswahl und ausstehende Installation niemals als fehlende Bilddateien
zusammenzählen. Alte Stilentscheidungen nicht automatisch aufheben; keine neue
Zuordnung aus Motiv oder Dateiname erfinden. Mechanikentscheidungen gehören nicht
in diesen Bildabgleich.
