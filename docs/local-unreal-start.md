# Lokaler Unreal-Start

Stand 1. November 2026: aktueller Build ins eigentliche Spielprojekt installiert,
Backend bereit, Dedicated unter dem vorhandenen Supervisor und Editor bis zur
normalen Charakterauswahl gestartet. Kein zusätzlicher Testlauf beim Deploy.

Spielprojekt: `E:/CelestAbyss_UE/CelestAbyss/CelestAbyss.uproject`.
Nach Charaktereinstieg öffnet **K** den Skillbaum der jeweiligen Klasse.
Die gespeicherten Definitionen und Ausführungen sind angebunden; persönliche
Lernstände und Toolbar-Belegungen werden aus dem normalen Charakterstand geladen.

Vorhandene Startpunkte aus `D:/Projects/celestAbyss`:

- Backend: `node server.js`.
- Dedicated: `node unreal/StartDedicated.mjs --start`. Dieser Starter übernimmt
  Authentifizierung, Instanzregistrierung und Speicherprüfung; keine Schlüssel
  in Befehlszeilen oder Clientassets kopieren.
- Editor/Charakterauswahl: `powershell -ExecutionPolicy Bypass -File unreal/StartDevelopment.ps1 -Mode Selection`.

Bereits laufende Komponenten nicht zusätzlich starten. Der Editor verwendet
`/Game/Frontend/L_Frontend`, der Dedicated `/Game/ThirdPerson/Lvl_ThirdPerson`.
Logs und Startnachweis: `tmp/deploy-start.json`, `tmp/dedicated-supervisor.log`,
`tmp/dedicated-unreal.log`; Editor unter Saved/Logs im Spielprojekt.
Mechanikübersichten: `single-target-runtime.md`, `physical-melee-areas.md`.

## Charaktereinstieg nach Replikationsfix (2026-11-01)

Der Dedicated lief beim gemeldeten Ladehänger bereits. Die Übertragung des
PlayerState scheiterte an 90.726 Byte gegenüber maximal 65.536 Byte pro Bunch.
FCelestProjectileRank repliziert jetzt ausschließlich elf vom Client benötigte
Felder; vollständige Ausführungswerte bleiben auf dem Dedicated vorhanden.
Eine Reflection-Prüfung sichert die vollständige Feldliste gegen Erweiterungen ab.

Neu gebaut, installiert und alle 30 nativen Testgruppen erfolgreich geprüft.
Danach Schurki über den normalen Login und Charaktereinstieg geladen:
Clientmeldung am 2026-11-01 00:25:19 UTC:
`[CelestDev] Dedicated Server admitted the test character; gameplay ready.`
Charakter im Testlevel, Lebens-/Manawerte und Skilltoolbar anschließend visuell
bestätigt. Kein Kampf-/Balancingtest. Charakterauswahl oder ein offener Port allein
reichen künftig nicht als Nachweis für einen funktionierenden Spieleinstieg.
Nachweise: `tmp/replication-start-fix-tests.log`,
`tmp/replication-start-fix-installed.json`, Clientlog im Spielprojekt.


## Klassenübergreifende Replikationsprüfung

Ein erfolgreicher Beitritt mit einer Klasse gilt nicht als Nachweis für die
anderen Skillkataloge. Der Tank meldete nach dem ersten ProjectileRank-Fix noch
75.010 Byte im PlayerState-Bunch (Grenze 65.536 Byte).

Die native Stealth-Testgruppe serialisiert deshalb zusätzlich die vollständigen
Skillkataloge aller Klassen aus `buildSkillLearningFixtures.js` mit
`FRepLayout::SerializePropertiesForStruct`. Pro Katalog gilt ein Budget unter
48.000 Byte, damit Platz für übrigen PlayerState und Protokoll bleibt. Das ist
eine Katalogmessung, keine Messung des vollständigen Actor-Bunches; den normalen
Dedicated-Beitritt weiterhin zusätzlich prüfen. Messwerte erscheinen als
`[CelestCatalogueBudget]` im nativen Testlog.

Dedicated-only sind insbesondere passive Kampftrigger, Schutz-/Lebensraubwerte,
permanente Statberechnungen und Buff-Ausführungswerte. Kosten, Cast-/Cooldownwerte,
Toggle-/Daueranzeige sowie tatsächlich vom Client benötigte Modifikatoren für
Mana-, Cooldown- und Dash-Tooltips bleiben verfügbar. Reflection-Tests prüfen
ProjectileRank, MovementBuffRank und ausgeschlossene Katalogfelder.


2026-11-01, klassenübergreifender Nachtrag: Tank-Ladehänger ebenfalls durch ein
übergroßes PlayerState-Paket verursacht (75.010 Byte). Buff-Ausführungsdaten und
rein serverseitige passive Katalogfelder von Replikation ausgeschlossen; benötigte
Clientdaten für Tooltips und Eingabe erhalten. Alle 13 vollständigen Klassenkataloge
per FRepLayout gemessen: 32.320–43.167 Byte, Knight 37.666 Byte, Budget unter
48.000 Byte. 31 native Gruppen und 19 gezielte JS-Tests grün, alle 261 Definitionen
DB-identisch. 89 installierte Dateien per Hash bestätigt.

Echter normaler Login und Dedicated-Beitritt für Herby, Lumi, Heili, Schurki,
Jürgen und Tanky erfolgreich, jeweils mit Charakter, Werten und vollständigem
Skillkatalog. Getrennte PIE-Sitzungen; der Menüwechsel wurde vom Python-Testhelfer
nicht zuverlässig ausgelöst und gilt ausdrücklich nicht als geprüft. Im frischen
Dedicated-Log keine Meldung über übergroße Bunches.

Dunkler Schleier deaktiviert beim Castbeginn einen zuvor laufenden Autoangriff
samt ausstehendem Nahkampfschlag, damit dieser nicht ungewollt die Tarnung bricht.
Native Regression prüft diesen Fall sowie Monstererkennung, Fokusverlust und
Wiedererkennung. Der konkrete gemeldete Sichttest beim Monster bleibt erneut
im Spiel zu prüfen; die genaue damalige Abbruchursache ist nicht protokolliert.
ChangeHealth meldet tatsächlich erhaltene Heilung als getrennte grüne +Zahl,
begrenzt auf den effektiven Lebensgewinn. Visuelle Sichtprüfung noch offen.
Nachweis: `tmp/all-classes-fix-proof.json`, `tmp/all-classes-live-entries.log`.


## Gemeinsamer Flächen-Batch (1. November 2026)

18 weitere Flächen-/Mehrfachangriffe mechanisch angebunden und gemeinsam installiert.
21 Dedicated-Pläne vorhanden; Sturm der Wut, Wutexplosion und Seelenplage bleiben
bis zum Sonderressourcenanschluss gegen kostenlose Aktivierung gesperrt.
Aurora Wellen bleibt zur vereinbarten Sichtabstimmung vertagt. Gruppenempfänger
sind weiterhin im separaten Gruppenschritt; Selbstwirkung ist angeschlossen.

40 gezielte JS-Tests und 33 native Gruppen erfolgreich; vollständige 13 Klassenkataloge
unter 48.000 Byte. 94 installierte Dateien per Hash bestätigt. Normaler Dedicated-Beitritt
mit Charakter, Werten und vollständigem Skillkatalog für Herby, Lumi, Heili, Schurki,
Jürgen und Tanky erfolgreich. Vor der Installation Schurki regulär gespeichert
(Level 64 in Charakterauswahl bestätigt). Editor nach Prüfungen geschlossen.
Nachweis: `tmp/batch-area-proof.json`; Mechaniken und Grenzen: `batch-area-runtime.md`.

## Lichtmagier-Effektgalerie

`/Game/Combat/Previews/L_LightmageEffectReview` enthält 17 Stationen für die
aktiven Skills der Luminet-/Lichtmagier-Linie. Im Editor startet
`py D:/Projects/celestAbyss/unreal/OpenLightmageEffectReview.py` fünf
übernommene Effektvorschauen und die Entwürfe für Festigung des Glaubens,
Urteil des Himmels, Aura Unterdrückung, Aurora Wellen, Strafendes Licht,
Heiliges Kreuz, Heilige Vernichtung, Göttliche Nova, Geheiligte Barriere und Luminus.
`--focus=74` zoomt zu den Lichtflügeln, `--focus=117` zu Urteil des Himmels, `--focus=165` zu Aura Unterdrückung, `--focus=211` zu Aurora Wellen, `--focus=213` zu Strafendes Licht,
`--focus=215` zum Kreuz, `--focus=216` zu den Lichtspeeren, `--focus=217` zur Nova,
`--focus=228` zur Geheiligten Barriere und `--focus=231` zur Lichtschwalbe.
Der Kartenbau prüft die gespeicherten Skillnummern gegen den Katalog und legt
den Stationsbericht in `tmp/lightmage-effect-review/stations.json` ab.

| Stand | Stationen |
| --- | --- |
| Vorhandene Vorschau | Himmelsbrecher (212) vom Druiden, Eislanze (29) und Energieschlag (36) von Druide und Heiler, Erste Hilfe (41) mit Standardheilung, Schwert des Lichts (101) vom Heiler |
| Galerievorschau mit Spielanbindung | Aura Unterdrückung (165), Geheiligte Barriere (228) |
| Weitere im Spiel angebundene Effektvorschauen | Festigung des Glaubens (74), Urteil des Himmels (117), Aurora Wellen (211), Strafendes Licht (213), Heiliges Kreuz (215), Heilige Vernichtung (216), Göttliche Nova (217), Luminus (231) |
| Spielausführung vorhanden, eigene Optik offen | Astralkörper (8), Licht kristallenes Gefängnis (218) |

Aura Unterdrückung sammelt beim Cast blaues Licht am Oberkörper. Nach
bestätigter Freigabe sinkt der Lichtimpuls mit kurzem Nebelsaum bis zu den
Füßen. Während der 180 Sekunden Wirkungsdauer folgt eine dezente blaue Kontur
etwa 3 cm über dem Charakter dem animierten Mesh. Die Galerieschleife zeigt
die Daueranzeige verkürzt.

Aurora Wellen richtet eine feste
Fläche von 6 × 4 m ab dem Caster zum ausgewählten Gegner aus. Nach 1,5 s
Himmelsauftakt folgen drei Trefferphasen bei 1,5, 2,25 und 3,0 s ab Freigabe.
Jede Welle erhält ein Drittel des Angriffs. Die mittleren 1,6 m erhalten den
vollen Wellenwert, die beiden Randstreifen den halben. Ausrichtung, Takt und
Schadensaufteilung sind vorläufig für die Sichtprüfung.

Bei jedem der drei Impulse rollt eine durchscheinende Lichtwelle vom Wirker
auf die Zielfigur zu. Ihr Kamm wächst bis zum Erreichen der Zielfigur, kippt
dann nach vorne und läuft flach aus. Der zusammenhängende Wellenkörper misst
vor dem Brechen 58 cm in Laufrichtung. Die violette Mitte geht beidseitig
über Blau und Grün in eine gelbe Außenkante über. Die Fokusansicht zeigt die
volle Breite von 4 m und die Bewegung über 6 m. In der Spielausführung
startet jede bestätigte Trefferphase eine solche Welle. Die Laufzeitdarstellung
übernimmt Breite, Länge und Richtung der Trefferfläche. Sie bricht am
ausgewählten Ziel dieser Phase, falls es zur Treffermenge gehört, sonst im
hinteren Viertel der Fläche. Die bestehenden Schadenszeitpunkte, Zonen und
Schadenswerte gelten weiterhin.

Die Geheiligte Barriere folgt dem Caster für 9 s und reduziert seinen
magischen Trefferschaden um 20 %. Der sichtbare Radius beträgt 4 m. Der Schutz
weiterer Verbündeter hängt an der Gruppenzuordnung auf dem Dedicated.
Galerie und Spiel zeigen eine transparente Goldkuppel mit einem
leuchtenden Bodenrand und hellen Kanten um die fünf- und sechseckigen Felder.
Sie wächst während der Castzeit von den Füßen des Wirkers nach
oben. Die Einzelansicht zeigt den Spielradius von 4 m. In der Galerieübersicht
ist die Kuppel verkleinert. Die später besprochene Prüfung von Treffern,
die die Kuppelhülle durchqueren, gehört zur offenen Schutzmechanik.

Lokale Prüfung am 1. Dezember 2026: 51 native Kampfgruppen und 14
HTTP-Tests bestanden. Alle 13 Klassenkataloge lagen zwischen 35.592
und 43.516 Byte. Lumi trat regulär dem Dedicated bei, mit geladenen
Werten, 32 Skills und HUD. Über die Spielleiste ausgelöst und am Client
beobachtet wurden der Aktivierungsdunst und die verbleibende Kontur
von Aura Unterdrückung sowie die Goldkuppel bis zu ihrem Ablauf.

Bei Heiliges Kreuz baut sich der goldene, 12 cm tiefe Lichtkörper in 0,2 Sekunden
auf. Seine breite Fläche zeigt zum Wirker. In der Vorschau fliegt er zum Ziel
und löst sich bei Kontakt in Lichtblitz und Bodenring auf. Das Kreuz fliegt
gerade zum beim Abwurf bestimmten Zielpunkt und verursacht beim Kontakt
einen magischen Treffer. Der Bodenring zeigt den Einschlag.

Bei Festigung des Glaubens öffnen sich nach bestätigter Buff-Aktivierung
kurz die goldenen Flügel am Charakter. Der bestehende Selbstbuff gewährt
weiter je Rang 3 Intelligenz und zieht 1 Willenskraft ab.

Bei Strafendes Licht baut sich der dünne Goldstrahl während der Castzeit von
0,3 Sekunden unmittelbar über dem Ziel auf.
Nach der vorläufigen Animationszeit von einer Sekunde fällt der Strahl herab.
Das Aufpralllicht beginnt 0,04 Sekunden vor Bodenkontakt, erreicht kurz danach
einmalig seinen Höhepunkt und dimmt mit dem Strahl wieder aus.

Bei Urteil des Himmels erscheint zunächst der goldene Grundzirkel mit Runen und
vier Pfeilformen. Zwei gebogene Lichtklingen fallen gleichzeitig herab und
zeichnen beim ersten Treffer das kompakte X zwischen den Pfeilen. Der Kreisrand leuchtet kurz auf.
Zwei Sekunden später pulsiert die ganze Fläche. Der Spielcode verwendet die
3,5 Meter Durchmesser der Vorschau und hält Kreaturen bis zum Puls im Kreis.
Das Material und die Vorlage lassen sich mit
`unreal/BuildHeavenJudgementPreviewAssets.py` in Unreal erzeugen und importieren.

Bei Luminus startet die goldene Lichtschwalbe mit drei Flügelschlägen und
490 cm/s. Ihre Flügel verwenden die goldene Federtextur von Festigung
des Glaubens, entlang der schmalen Schwalbenflügel abgebildet.
Sobald sie bis auf drei Meter an das seitliche Vorschauziel
herangekommen ist, gleitet sie in einem Bogen darauf zu. Dabei neigt sie
sich bis zu 20 Grad nach innen und richtet sich am Kontakt wieder auf.
Ein mitfliegendes Punktlicht hellt die unmittelbare Umgebung auf. Die
Galerie spielt den Suchflug mit 55 Prozent Tempo ab. Im Spiel folgt die
Schwalbe ohne Ziel zuerst der Blickrichtung. Sie fliegt mit 400 cm/s bis zu
zehn Sekunden und hält sich bei erkennbarem Boden ungefähr einen Meter
darüber. Für Wände prüft sie den Kurs bis zu vier Meter voraus. Sichtbare
Kreaturen kann sie in einem kugelförmigen Umkreis von vier Metern erfassen.
Mit gewähltem Ziel nimmt sie sofort Kurs darauf. Beim Nahkontakt darf die
Schwalbe tiefer auf das Ziel einschwenken. Unter einer niedrigen Decke senkt
sie ihre Flughöhe, und auf eine ansteigende Bodenfläche reagiert sie mit
einer Steigbewegung. Luminus lässt sich in Bodenbewegung wirken.

Der separat ausgeführte alte Test `Celest.MovingTarget.Core` meldet bereits
mit dem vorher installierten Plugin zwölf fehlgeschlagene Prüfungen der
Klassenpaletten von Orb, Halo und Schweif. Der Freigabelauf prüft Luminos
über `Celest.Skills.LuminosFlight` und die vier anderen Skills über
`Celest.Skills.BatchArea`.

Bei Schwert des Lichts tritt die Klinge in 15 Metern Höhe hervor, auf derselben
Höhe wie Himmelsbrecher. Nach einer kurzen Pause richtet sie sich auf die
aktuelle Zielposition aus. Beim Abflug wird die Flugbahn festgelegt. Der Flug
dauert in der Vorschau rund 0,67 Sekunden. Die Klinge fliegt langsam an und
beschleunigt sichtbar bis zum Treffer, rund 1,87 Sekunden nach Beginn des Casts.

Bei „Heilige Vernichtung“ entstehen drei 60 cm lange goldene Lichtspeere während
der Castzeit von 0,1 Sekunden. Links erscheint zuerst, dann folgen Mitte und rechts.
Der mittlere Speer fliegt beim Castende los, links folgt nach 0,175 Sekunden
und rechts nach 0,35 Sekunden. Bei der Galeriedistanz endet der letzte Flug 0,50 Sekunden nach
Castende. Die Vorschau verteilt die Zielpunkte nach dem Muster der Pfeile und
prüft den Kontakt mit der Körperoberfläche des Dummys. Die Zielpunkte wechseln
mit jeder Salve. Die Speere haben einen spitzen Lichtkern, einen weichen
goldenen Saum aus leuchtenden Materialien.

Göttliche Nova ist auch beim Heiler spielbar. Die Spieloptik lässt die Kugel
in den letzten 0,46 Sekunden vor dem Einschlag schrumpfen. Luminet und
Lichtmagier lernen Himmelsbrecher ab Charakterstufe 60. Energieschlag
ist für diese Linie bis Rang 5 lernbar.

Für bestehende lokale Spielstände prüft `node scripts/applyLuminetSkillSwap.js --check`
die Zuordnungen und die Rückerstattung. `--apply` übernimmt den Wechsel bei
geschlossenen Spielsitzungen in der Entwicklungsdatenbank.

Beim Luminet-Wechsel lagen zwei bekannte Fehler im vollständigen Node-Testlauf vor.
Die Butcher-Skillbaumprüfung findet den erwarteten Skill 14 nicht und die
Rotationsprüfung beanstandet den Cooldown von Schmetterschlag.
Der Integrationsstand der neuen Aura- und Barriereoptik zeigt dieselben zwei
Fehler bei 778 bestandenen Node-Tests.

## Herbalist-Effektgalerie

`/Game/Combat/Previews/L_HerbalistEffectReview` enthält 16 Stationen für
die aktiven Skills von Kräuterkundler und Hexer. Im Unreal-Editor startet
`py D:/Projects/celestAbyss/unreal/OpenHerbalistEffectReview.py` die zehn
Vorschauschleifen. Eislanze (29), Lebensessenz (71) und Windschlitzer (221)
verwenden vorhandene Effekte. Bei Ewigem Eis (46) ist der Frost am Ziel
als Referenz zu sehen, bei Aura Unterdrückung (165) die Fassung des
Lichtmagiers. Die übrigen sechs Stationen sind für die Effektgestaltung offen.

`--focus=31` zeigt den Entwurf für Elektrisches Feld im Originaldurchmesser
von vier Metern. Rechts steht der Wirker außerhalb des Felds. Bei der Freigabe
seiner kurzen Zauberbewegung lädt sich der Boden um das mittlere Ziel auf.
Die elektrischen Risslinien leuchten auf dem vorhandenen Galerieboden bis
zum flimmernden Rand, an dem schmale blaue Schwaden aufsteigen.
Zwischen Treffern wölben sich kurze Lichtbögen von einem Bodenpunkt zum
nächsten. Ein kleiner Lichtimpuls markiert ihren Bodenkontakt.
Bei der Freigabe und den beiden Ticks auf Stufe 1 laufen räumliche Entladungen
zu den Füßen der Ziele. Kurze Funken markieren den Kontakt am Bein.
`--capture` speichert Cast, Anlauf, Kontakt und die Ladung zwischen den Treffern.

`--focus=56` zeigt Geladenen Nebel mit acht Metern Durchmesser. Um das
anvisierte Ziel breitet sich blauvioletter Bodennebel aus. Die erste Entladung
kommt nach 1,5 Sekunden, weitere folgen alle vier Sekunden innerhalb der
Laufzeit. Zwischen den Impulsen wandern mehrere kleine blauviolette Blitze
auf unterschiedlichen Höhen und an wechselnden Stellen durch die Schwaden.
`--focus=56 --mist-rank=15` zeigt alle fünf Entladungen bei
18 Sekunden Laufzeit. Der Schaden einer Anwendung verteilt sich auf ihre
Impulse. `--capture` zeigt den aufgebauten Nebel vor, während und nach
der ersten Entladung.

`--focus=57` zeigt den Entwurf für Gezielter Blitz. Während der 0,2 Sekunden
Castzeit sammelt sich blauweißes Licht an der rechten Hand. Nach der Freigabe
wächst ein verzweigter Blitz zum Oberkörper eines einzelnen Ziels. Ein kurzer
Lichtimpuls und Funken markieren den Kontakt. Als Vorschaupose dient die
vorhandene einhändige Wurfbewegung des Herbalist. Mit `--capture` werden
Ladung, Blitz auf dem Weg zum Ziel und Treffer als Standbilder gespeichert.

`--focus=69` zeigt Kugelblitz nach Bildreferenz 026. Ein cyanweißer Kern,
blaue Adern und feine violette Entladungen formen die Kugel. An der rechten
Hand wächst sie während der 0,2 Sekunden Castzeit in zwei Schüben von klein
über mittel auf Wurfgröße. Danach fliegt sie zum Ziel und
entlädt sich beim ersten Kontakt am Oberkörper. Die Flugzeit von 0,36
Sekunden dient der Sichtprüfung. Mit `--capture` werden die drei Größen
während der Ladung sowie Flug und Treffer als Standbilder gespeichert.

Mit `--focus=112` zeigt Tobender Sturm eine Gewitterwolke in Originalgröße.
Aus mehreren dreidimensionalen Wolkenkörpern entsteht ein zusammenhängendes
Volumen mit dunkler Unterseite. Die Wolke beginnt kompakt, wächst vor allem
in die Länge und reicht am Ende ungefähr 15 Meter über den Zielboden. Seitlich
läuft sie bei etwa 12 Metern Radius weich aus. Der Bodenschatten bleibt auf
die engere Wirkfläche ausgerichtet. Blitze zu äußeren Zielen beginnen auf
der jeweiligen Seite der Wolke.
Eine Lichtfunktion dämpft das gerichtete Hauptlicht in der Fokusansicht dort,
wo der Lichtweg die Wolke kreuzt. Zwei Blitzwellen zeigen den Takt von Rang 1.
Pro Welle wachsen bis zu fünf Blitze in 0,16 Sekunden von der Wolke auf ihre
Ziele zu. Beim Kontakt flammt das Innere der Wolke kurz blau auf.
Die Darstellung ist ein Entwurf für den Editor.

Für die Spielanbindung ist vereinbart, dass jede Welle ihre Ziele vor dem
Blitzstart innerhalb von 8 Metern auswählt. Die Blitzspitze folgt dem
festgelegten Ziel bis zu 16 Meter vom Wolkenmittelpunkt. Bei Zielverlust
durch Verlassen dieses Radius oder Teleport endet die Verfolgung. Der
Blitz setzt seinen Abstieg fort und schlägt ohne Schaden in den Boden ein.
Die nächste Welle erfasst ihre Ziele erneut im 8-Meter-Kreis.

Der Start gleicht die gespeicherten Stationsnummern mit dem Skillkatalog ab.
Mit `--capture` entstehen eine Übersicht beziehungsweise in der Fokusansicht
Aufnahmen vor dem Zauber, beim Aufbau, mit ausgebildetem Schatten, während
des Blitzabstiegs und beim Einschlag.
Die Übersicht und der Stationsbericht erscheinen unter `tmp/herbalist-effect-review`.

### Spielanbindung der drei Blitzskills

Gezielter Blitz (57) und Kugelblitz (69) verwenden den vorhandenen
Dedicated-Projektilpfad. Die einhändige Wurfbewegung dient als aktuelle
Spielpose. Kugelblitz wächst während des effektiven Casts in zwei Stufen
auf seine Wurfgröße. Die Fluggeschwindigkeiten liegen bei 90 m/s für den
gezielten Blitz und 15,5 m/s für die Kugel. Der Dedicated bestätigt den
Kontakt und der Client stellt den Treffer am tatsächlichen Kontaktpunkt dar.

Tobender Sturm (112) wählt seine Ziele 0,16 Sekunden vor der jeweiligen
Trefferwelle innerhalb des 8-Meter-Kreises. Ein gestarteter Blitz bleibt
beim ausgewählten Ziel bis zum 16-Meter-Radius. Auffällige Positionssprünge,
Stadt und Zielverlust führen zum sichtbaren Fehlschlag am Boden. Jeder
Treffer bleibt Teil der bereits vorhandenen serverseitigen Welle. Die
Wolkenoptik ist clientseitig. Im Spiel stellt eine Projektion auf die
Oberflächen die örtliche Verdunklung dar. Die Galerie verwendet dafür
eine Lichtfunktion an ihrer Vorschau-Sonne.

Lokale Prüfung am 1. Dezember 2026. Der Build, 51 native Kampf-Testgruppen,
14 HTTP-Tests und 19 gezielte Backendtests bestanden. Der Installer prüfte
13 aktualisierte Dateien per Hash. Der reguläre Dedicated-Beitritt mit
Lumi zeigte geladene Werte und den vollständigen Katalog mit 32 Skills.
Die Abmeldung blieb im Client in der Speicheranzeige hängen. Beim Beenden
des unveränderten Testclients speicherte der Dedicated den Charakter und
schloss die Sitzung. Das verfügbare Testkonto hatte keinen Herbalist.
Die Live-Casts dieser drei Skills bleiben zur Sichtprüfung offen.
Die bekannte Butcher-Voraussetzungsprüfung und die Abklingzeitprüfung für
Schmetterschlag aus `frontend-level.md` waren nicht Teil des gezielten
Backendlaufs.

## Druiden-Effektgalerie

`/Game/Combat/Previews/L_DruidEffectReview` enthält 15 Stationen für aktive
Skills von Druide und Alchemist, einschließlich der Buffs und Naturgeist.
`OpenDruidEffectReview.py` liest die Skillnummern und Namen aus `data/skills.json`
und prüft sie beim Öffnen gegen die Map. Die klassenübergreifenden Standard-Skills
Tamen (133), Beschwören (136) und Zurückrufen (137) haben eigene Begleiter-Vorschauen.

Im Unreal-Editor startet `py D:/Projects/celestAbyss/unreal/OpenDruidEffectReview.py`
die Schleifen für Eislanze (29), Eisranken (30) und Energieschlag (36). Die
Vorschau läuft im Editor-Viewport. Die übrigen Stationen dienen der gemeinsamen
Sichtung. Das Stationsprotokoll liegt unter `tmp/druid-effect-review/stations.json`.

Spieltests laufen über den üblichen Login und Charakterbeitritt zum Dedicated
auf `/Game/ThirdPerson/Lvl_ThirdPerson`.

### Spielanbindung der Druiden-Effekte

Windschlitzer (221) und Macht des Wassers (193) haben eigene Laufzeiteffekte.
Die Spielanbindung ergänzt bei Windfesseln (125) die bodennahe Brise und den
Griff am getroffenen Ziel. Die Spielwirkung bleibt der Schadenstreffer mit
Angriffstempo-Senkung. Anheben und artspezifische Immunitäten sind offen.
Bei Herr der Elemente (194) erscheinen Wind, Erde, Wasser und Feuer entlang
des Charakters, sobald der Dedicated den Eigenbuff bestätigt.

Himmelsbrecher (212) trifft das ausgewählte Ziel bei der Freigabe und nach
2,5 Sekunden erneut. Die beiden Lichtsäulen beginnen 15 Meter über dem
Zielboden. Manaexplosion (219) verbraucht das aktuelle Mana bei der Freigabe
und trifft einmal im vorläufigen Radius von 2,35 Metern um den Anwender.
Ätherregen (9) zeigt Regen, Dampf vor dem Tick und den Selbstheileffekt.
Körperzonen und Gruppenheilung bleiben separate Anschlüsse. Vakuumimpuls (118)
zeigt Verdichtung und Druckwelle an den bestehenden Sog- und Trefferphasen.

### Himmelsbrecher (212)

`OpenDruidEffectReview.py --focus-skybreaker` zeigt den ersten Effektentwurf.
Das Licht sammelt sich beim Anwender. Nach der Grundcastzeit von 0,6 Sekunden
trifft eine goldene Lichtsäule die Zielfigur. Nach dem vorläufigen Abstand von
2,5 Sekunden folgt ein zweiter Einschlag mit breiterer Bodenwelle. Beide
Strahlen beginnen 15 Meter über dem Zielboden. Die Breite dient der
Sichtprüfung. Die Trefferfläche im Spiel ist noch offen.

### Ätherregen (9)

`OpenDruidEffectReview.py --focus-ether-rain` zeigt den Regen in einem
stationären Feld mit 3 Metern Radius. Die Vorschau verwendet die 0,6 Sekunden
Grundcastzeit und die vier Ticks der Maximalstufe. Türkiser Regen fällt bis
zum Boden. Seine Oberkante liegt 1,50 Meter über dem anvisierten Ziel,
mindestens aber 3,50 Meter über dem Boden. Violetter Dampf steigt ungefähr
0,2 Sekunden vor dem Tick an der von oben getroffenen Seite zweier
wechselnder Gegner auf. Bei den aufrechten Testfiguren sind das Kopf und
Schultern. Nach dem Treffer erscheint der Standard-Heileffekt beim
Anwender und beim Verbündeten im Feld. Die Figuren und ihre Treffer sind
Teil der Vorschau.

Für die spätere Körperzonen-Anbindung den Dampf an der von oben erreichten
Oberfläche der tatsächlich im Feld liegenden Zonen erzeugen. Am Schwanz
eines ausgestreckten Basilisken bleibt der Effekt beim Schwanz. Liegen bei
einem eingerollten Basilisken Kopf, Rücken und Schwanz im Feld, kann der
Dampf an allen drei Stellen erscheinen. Der Basilisk zählt dabei pro Tick
als ein getroffener Gegner für Schaden und daraus berechnete Heilung.

### Windschlitzer (221)

`OpenDruidEffectReview.py --focus-wind` stellt die Kamera auf den Windschlitzer
und spielt den Entwurf zwischen zwei Vorschaufiguren ab. `--slow-wind` öffnet
dieselbe Ansicht bei halber Wiedergabegeschwindigkeit. Während der 0,2 Sekunden
Grundzauberzeit zieht der Wind einen fast geschlossenen Kreis um die Füße und
hebt zwei Blätter an. Er steigt am hinteren rechten Bein zum Knie und über die
andere Körperseite zur Schulter. Auf dem Weg kommt ein drittes Blatt dazu.
Bei der Freigabe erscheint die Sichel auf Schulterhöhe. Der Sammelwind klingt kurz aus,
während die Sichel bereits fliegt. Die Flugzeit ergibt sich aus der Distanz bei
8 m/s, der Geschwindigkeit des vorhandenen Skillprojektils. Ein kurzer Schnitt
markiert den Kontakt. Begleitwind und Blätter ziehen daran vorbei.

Das Vorschaumaterial nutzt `T_Wind` aus dem vorhandenen MegaMagicVFXBundle unter
`/Game/MegaMagicVFXBundle/VFX/MagicShieldsVFX/Essentials/Textures`. Im Spiel
steuert die bestätigte Castzeit den Sammelwind. Die Sichel folgt dem
Dedicated-Projektil und der Schnitt erscheint bei einem bestätigten Treffer.
Die Sichel wird auf Schulterhöhe freigegeben und fliegt ohne vorgegebene
Abschusskurve auf das Ziel zu. Bei Bewegung verfolgt sie das Ziel im Rahmen
der vorhandenen Projektilreichweite.

### Eislanze (29), Eisranken (30) und Energieschlag (36)

Bei Eislanze markiert der Dedicated beim Castbeginn den Boden unter dem
anvisierten Gegner. Frost breitet sich während der effektiven Castzeit auf
dieser festen Stelle aus. Darauf wachsen zunächst die kleine Hauptspitze
und die Seitenkristalle. Beim Castende schießt die Hauptspitze hoch, auch
wenn der Gegner ausgewichen ist. Nur das anvisierte Ziel erhält den
einmaligen Treffer und den Rüstungseffekt, wenn es noch im Trefferbereich
steht. Ein abgeschlossener Fehlschlag verbraucht Mana und startet den
Cooldown. Ein abgebrochener Cast entfernt den Bodenfrost. Die Druiden-Galerie
zeigt beide Phasen mit der Grundcastzeit von 0,6 Sekunden.

Druide und Heiler verwenden für Energieschlag dieselbe warmweiße
Projektil- und Trefferoptik aus der gemeinsamen Vorschau. Der Flug startet
geradlinig. Die kurvigen Varianten der Stab-Auto-Attacks bleiben erhalten.
Eisranken entstehen am Ziel bei der Freigabe und führen ihren magischen
Ersttreffer dort aus. Die Stachelvariante setzt weiterhin Dornige Rose voraus.

### Macht des Wassers (193)

`OpenDruidEffectReview.py --focus-water` stellt die Kamera auf den Wasserbuff.
`--slow-water` spielt die Vorschau bei halber Geschwindigkeit ab. Anwender
und Gruppenmitglied zeigen gleichzeitig den Empfängereffekt. Die Figur in der
Mitte dient als Vergleich. Eine durchgehende Wasserspur läuft zunächst fast einmal flach um
die Füße. Dieselbe Spur steigt anschließend als schmale Spirale um den Körper
bis knapp über Kopfhöhe auf und klingt von unten nach oben aus. Das Wasser
hat einen ovalen Querschnitt, unregelmäßig wandernde Reflexe und dezente
Lichtbrechung. Kleine Wassertropfen lösen sich beim Aufstieg seitlich aus der
Spur, werden kurz mitgetragen und sinken leicht ab.

Die Wasserspur verwendet die animierte Wasserstruktur des
Tsunami-Spritzmaterials aus dem MegaMagicVFXBundle (`MF_MotionMaterial` und
`T_TilingNoise` unter `MagicalExplosionsVFX/Essentials`). Ohne diese optionalen
Assets bleibt die Vorschau mit vereinfachter Wasserstruktur verfügbar. Im
Spiel startet der Effekt nach erfolgreicher Buff-Anwendung beim Anwender.
Für weitere Empfänger im Gruppenradius braucht der Dedicated eine
Gruppenzuordnung und die serverseitige Verteilung dieses Buffs.

`BuildDruidSkillRuntime.py` bäckt die Effektmaterialien und das Wassermesh
im Unreal-Hostprojekt. Für den lokalen Build gehören `T_Wind`,
`MF_MotionMaterial` und `T_TilingNoise` aus dem lizenzierten Magiepaket
unter denselben Paketpfaden ins Hostprojekt. Der Plugin-Installer prüft
die Effektdateien im selben Freigabelauf wie das Plugin.

Am 27. November 2026 wurden beide Effekte mit dem geprüften Plugin ins
Spielprojekt installiert. 50 native Kampfprüfungen und 14 native HTTP-Tests
mit 29 Fixture-Aufrufen bestanden. Der normale Einstieg zum neu gestarteten
Dedicated wurde mit einem Heiler-Testcharakter geprüft. Der Client zeigte
32 Skills, 26 Werte und das HUD. Die beiden Druiden-Skills wurden in den
nativen Prüfungen ausgeführt. Eine Live-Sichtung beim Cast eines Druiden
steht noch aus.
