# Ressourcenbilder vom 19.11.2026

Alle 17 PNG-Originale sind unverändert und mit sprechenden Dateinamen in
`ItemImages/Originals` gesichert. Der Downloadordner bleibt unverändert.
`ItemImages/resource-audit-20261119.json` dokumentiert Ursprungsdateinamen,
Maße, SHA-256 und Alphakanal. Alle 17 enthalten echte Transparenz; 11 sind
nicht quadratisch. Die Bilder wurden weder gestreckt noch zugeschnitten oder
neu freigestellt. Unreal akzeptiert ihre Originalabmessungen.

| Bilddatei | Vorhandenes Item |
| --- | --- |
| ghost-rose-extract.png | Geisterrosenextrakt / Ghost Rose Extract |
| ghost-rose.png | Geisterrose / Ghost Rose |
| dawn-petal.png | Morgenblüte / Dawn Petal |
| duskbloom.png | Dämmerblüte / Duskbloom |
| phoenix-feather.png | Phönixfeder / Phoenix Feather (technischer Name Phoenix Feath bleibt erhalten) |
| dragon-tooth.png | Drachenzahn / Dragon's Tooth |
| snowdrop.png | Schneeglöckchen / Snowdrop |
| shadow-lily.png | Schattenlilie / Shadow Lily |
| shadow-herb.png | Schattenkraut / Shadow Herb |
| blood-thistle.png | Blutdistel / Blood Thistle |
| mandrake-root.png | Alraunenwurzel / Mandrake Root |
| iron-ore.png | Eisenerz / Iron Ore, einschließlich Laufzeitressource |
| raw-meat.png | Fleisch, derzeitiger Laufzeitschlüssel test-pet-meat |
| poison-mushroom.png | Giftpilz, Laufzeitressource |
| berries.png | Beeren, Laufzeitressource |

Die beiden zurückgestellten Quellen sind `dragon-scales.png` und
`dawn-petal-alternative.png`. Beide haben trotz Alphakanal deutliche helle
Hintergrundreste. Die rosafarbene Blüte bleibt eine Alternative zur ausgewählten
goldenen Morgenblüte. Für Drachenschuppen wurde kein passendes bestehendes
Material-Item gefunden; es wird dafür kein neues Gameplay-Item angelegt.

Der Katalogabgleich hat ausschließlich Bildfelder an 25 vorhandenen Items
einschließlich der 13 früheren Zuordnungen geschrieben und die übrigen Felder
aller 613 Items unverändert zurückgelesen. Ein Transaktionsbackup liegt in tmp.
Die drei reinen Laufzeitfutter werden nicht als neue Datenbank-Items angelegt.
`data/item-images.json` unterscheidet sie über runtimeKey. Die vollständige
Auswahl enthält nun 26 Texturen für 28 Item-Zuordnungen, weil die früheren
drei Elixiere gemeinsame Bildregionen verwenden.

Importziel ist `/Game/UI/Icons/Items/Assigned`, mit UI-Texturgruppe, sRGB,
Editor-Icon-Kompression, ohne Mipmaps und mit UI-Maximalgröße 512. Die lokale
Freigabeliste und ihre native Prüfung werden aus demselben Manifest erzeugt.
Der normale Release-Installer berücksichtigt jetzt auch diese Texturen und
prüft ihre Hashes zusammen mit dem gebauten und getesteten Modul.

Prüfung: Import und Rücklesen der 26 Texturzuordnungen erfolgreich, Unreal-Build
und nativer Test `Celest.ItemIcons.AssignedAssets` bestanden. Alle 41 nativen
CombatReuse-Gruppen sind grün, ebenso die 13 gezielten Backend-Prüfungen für
Bildquellen, Laufzeitzuordnung, Transparenzbericht und Inventar/Pets.
Auch die 14 nativen Frontend-Tests und 29 isolierten HTTP-Anfragen sind bestanden.
Der bekannte Backend-Gesamtstand des vorherigen Integrationsstands ist 765/767
mit unveränderten Fehlern bei Butcher-Skill 14 und Schmetterschlag; die Gesamtsuite
wurde für diese Bildzuordnung nicht erneut ausgeführt.

Die Installation war zunächst bis zur Neustartentscheidung zurückgestellt.
Nach Nutzerfreigabe am 19.11.2026 wurden der geprüfte Stand installiert und
Backend, Dedicated sowie Client neu gestartet. Alle 26 installierten Itemtexturen
stimmen per Hash mit dem Testhost überein. Dieter ist normal beigetreten; die vier
Ressourcenreferenzen sind im geladenen Laufzeitkatalog bestätigt. Fleisch,
Eisenerz, Giftpilz und Beeren wurden im tatsächlichen Inventar sichtbar geprüft.
Das Inventar bleibt für den Nutzer geöffnet. `ItemImages/unreal-installation.json`
enthält den aktualisierten Installationsnachweis. Keine Änderungen an
Replikationsfeldern, Charakterinitialisierung, Futterregeln oder Spielwerten.
