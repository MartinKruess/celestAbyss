param([string[]]$SetNames = @('SpellSet02','SpellSet03','SpellSet04'))
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$inputDirectory = 'C:/Users/Nitram-PC/Downloads/skills'
$outputRoot = Join-Path $PSScriptRoot 'UI/Icons/Skills'
$sets = @(
    @{ directory='SpellSet02'; source='Sechs Magie-Fähigkeiten im Raster.png'; rectangles=@(
        @(12,8,488,473), @(520,8,498,473), @(1037,8,489,473),
        @(13,500,489,508), @(520,500,498,508), @(1037,500,489,508)
    ); icons=@(
        @{number=16;name='Wasserfesseln';file='wasserfesseln-016.png'},
        @{number=125;name='Windfesseln';file='windfesseln-125.png'},
        @{number=31;name='Elektrisches Feld';file='elektrisches-feld-031.png'},
        @{number=56;name='Geladener Nebel';file='geladener-nebel-056.png'},
        @{number=$null;name='Offen: Windtornado';file='Unassigned/windtornado.png';candidates=@('Tobender Sturm (112)')},
        @{number=133;name='Tamen';file='tamen-133.png'}
    )},
    @{ directory='SpellSet03'; source='Magische Elementarzauber im Raster.png'; rectangles=@(
        @(9,7,495,482), @(520,7,496,482), @(1032,7,495,482),
        @(9,506,495,502), @(520,506,496,502), @(1032,506,495,502)
    ); icons=@(
        @{number=256;name='Felsensalve';file='felsensalve-256.png'},
        @{number=38;name='Erdbeben';file='erdbeben-038.png'},
        @{number=39;name='Erdbrecher';file='erdbrecher-039.png'},
        @{number=15;name='Beben';file='beben-015.png'},
        @{number=62;name='Infernal Zyklon';file='infernal-zyklon-062.png'},
        @{number=220;name='Bannmagie';file='bannmagie-220.png'}
    )},
    @{ directory='SpellSet04'; source='Magische Fähigkeiten im kosmischen Kampfraster.png'; rectangles=@(
        @(10,8,494,481), @(520,8,496,481), @(1032,8,495,481),
        @(10,506,494,502), @(520,506,496,502), @(1032,506,495,502)
    ); icons=@(
        @{number=103;name='Seelenfessel';file='seelenfessel-103.png'},
        @{number=224;name='Macht des Feuers';file='macht-des-feuers-224.png'},
        @{number=192;name='Macht des Felsens';file='macht-des-felsens-192.png'},
        @{number=$null;name='Offen: Elementaraura';file='Unassigned/elementaraura.png';candidates=@('Adaption (5)','Naturgewalt (81)')},
        @{number=1;name='Erleuchtung';file='erleuchtung-001.png'},
        @{number=$null;name='Offen: Roter Krieger';file='Unassigned/roter-krieger.png';candidates=@('Provozieren (158)','Aggressive Kraftentladung; noch kein Skill festgelegt')}
    )},
    @{ directory='SpellSet05'; source='Kosmische Magie der sechs Kräfte.png'; rectangles=@(
        @(10,8,494,481), @(520,8,496,481), @(1032,8,495,481),
        @(10,505,494,503), @(520,505,496,503), @(1032,505,495,503)
    ); icons=@(
        @{number=118;name='Vakuumimpuls';file='vakuumimpuls-118.png'},
        @{number=234;name='Zorn des Henkers';file='zorn-des-henkers-234.png';userLabel='Ruf des Henkers'},
        @{number=235;name='Meteoritenschauer';file='meteoritenschauer-235.png'},
        @{number=$null;name='Offen: Himmlisches Schwert';file='Unassigned/himmlisches-schwert.png';candidates=@('Nutzerbezeichnung: Himmlisches oder Heiliges Schwert; Katalogzuordnung noch offen')},
        @{number=212;name='Himmelsbrecher';file='himmelsbrecher-212.png'},
        @{number=$null;name='Offen: Göttliche Nova';file='Unassigned/goettliche-nova.png';candidates=@('Göttliche Nova (217)')}
    )}
    ,
    @{ directory='SpellSet06'; source='6.png'; rectangles=@(
        @(10,8,494,481), @(520,8,496,481), @(1032,8,495,481),
        @(10,506,494,502), @(520,506,496,502), @(1032,506,495,502)
    ); icons=@(
        @{number=$null;name='Vorschlag: schildtreffer';file='Unassigned/schildtreffer.png';candidates=@('Schildstoß (94)','Aktive Deckung (171)')},
        @{number=$null;name='Vorschlag: gefluegelter-schild';file='Unassigned/gefluegelter-schild.png';candidates=@('Göttlicher Schutz (59)')},
        @{number=$null;name='Vorschlag: schildansturm';file='Unassigned/schildansturm.png';candidates=@('Schildsturm (95)')},
        @{number=$null;name='Vorschlag: kreisende-schilde';file='Unassigned/kreisende-schilde.png';candidates=@('Schutz Aura (82)')},
        @{number=$null;name='Vorschlag: feuerwirbel-mit-krieger';file='Unassigned/feuerwirbel-mit-krieger.png';candidates=@('Sturm des Feuers (110)')},
        @{number=$null;name='Vorschlag: feuergeschoss';file='Unassigned/feuergeschoss.png';candidates=@('Feuerball (49); alternatives Motiv, vorhandenes Icon erhalten')}
    )},
    @{ directory='SpellSet07'; source='7.png'; rectangles=@(
        @(10,8,494,481), @(520,8,496,481), @(1032,8,495,481),
        @(10,506,494,502), @(520,506,496,502), @(1032,506,495,502)
    ); icons=@(
        @{number=$null;name='Vorschlag: flammen-und-verdammte';file='Unassigned/flammen-und-verdammte.png';candidates=@('Feuer der Verdammten (48); Farbgebung weicht von bläulich-schwarzen Astralflammen ab')},
        @{number=$null;name='Vorschlag: schrei-mit-seelen';file='Unassigned/schrei-mit-seelen.png';candidates=@('Schrei der Unterwelt (99)')},
        @{number=$null;name='Vorschlag: steinerner-krieger';file='Unassigned/steinerner-krieger.png';candidates=@('Standhaft (140)','Stählerne Rüstung (107)')},
        @{number=$null;name='Vorschlag: krieger-mit-attributsymbolen';file='Unassigned/krieger-mit-attributsymbolen.png';candidates=@('Volles Potential (163)','Stolz des Kriegers (160)')},
        @{number=$null;name='Vorschlag: rote-wutaura';file='Unassigned/rote-wutaura.png';candidates=@('Energie der Wut (161)','Ausbruch der Wut (13)')},
        @{number=$null;name='Vorschlag: rote-klinge';file='Unassigned/rote-klinge.png';candidates=@('Wutklinge (128)')}
    )}
    ,
    @{ directory='SpellSet08'; source='passiv2.png'; rectangles=@(
        @(10,8,494,481), @(520,8,496,481), @(1032,8,495,481),
        @(10,506,494,502), @(520,506,496,502), @(1032,506,495,502)
    ); icons=@(
        @{number=18;name='Bogenschießtraining';file='bogenschiesstraining-018.png'},
        @{number=7;name='Armbrusttraining';file='armbrusttraining-007.png'},
        @{number=131;name='Zweihändiges Axttraining';file='zweihaendiges-axtraining-131.png'},
        @{number=26;name='Dual Axttraining';file='dual-axtraining-026.png'},
        @{number=102;name='Schwerttraining';file='schwerttraining-102.png'},
        @{number=93;name='Schildangriffstraining';file='schildangriffstraining-093.png'}
    )},
    @{ directory='SpellSet09'; source='passiv1.png'; rectangles=@(
        @(10,8,494,481), @(520,8,496,481), @(1032,8,495,481),
        @(10,506,494,502), @(520,506,496,502), @(1032,506,495,502)
    ); icons=@(
        @{number=201;name='Waffentraining';file='waffentraining-201.png'},
        @{number=144;name='Rüstungstraining';file='ruestungstraining-144.png'},
        @{number=45;name='Erweiterung des Körpers';file='erweiterung-des-koerpers-045.png'},
        @{number=44;name='Erweiterung des Geistes';file='erweiterung-des-geistes-044.png'},
        @{number=139;name='Ausdauertraining';file='ausdauertraining-139.png'},
        @{number=43;name='Erweiterung der Sinne';file='erweiterung-der-sinne-043.png'}
    )}
    ,
    @{ directory='SpellSet10'; source='passiv3.png'; rectangles=@(
        @(10,8,494,481), @(520,8,496,481), @(1032,8,495,481),
        @(10,506,494,502), @(520,506,496,502), @(1032,506,495,502)
    ); icons=@(
        @{number=22;name='Dolchtraining';file='dolchtraining-022.png'},
        @{number=138;name='Zucht';file='zucht-138.png'},
        @{number=134;name='Bindung';file='bindung-134.png'},
        @{number=245;name='Breitschwert-Training';file='breitschwert-training-245.png';userLabel='Zweihand-Schwert-Training'},
        @{number=$null;name='Offen: Streitkolben';file='Unassigned/streitkolben.png';candidates=@('Zweihändiges Streitkolbentraining (132)','Streitkolbentraining (252)');note='Nutzer ist mit dem Motiv noch unsicher: magischer Waffencharakter fehlt. Keine feste Zuordnung.'},
        @{number=135;name='Kontrolle';file='kontrolle-135.png'}
    )}
)
foreach ($set in ($sets | Where-Object { $_.directory -in $SetNames })) {
    $directory = Join-Path $outputRoot $set.directory
    if (Test-Path -LiteralPath $directory) { throw "Output already exists: $directory" }
    $sourcePath = Join-Path $inputDirectory $set.source
    $source = [System.Drawing.Bitmap]::FromFile($sourcePath)
    try {
        if ($source.Width -ne 1536 -or $source.Height -ne 1024) { throw "Unexpected dimensions: $sourcePath" }
        New-Item -ItemType Directory -Path (Join-Path $directory 'Source') -Force | Out-Null
        New-Item -ItemType Directory -Path (Join-Path $directory 'Unassigned') -Force | Out-Null
        Copy-Item -LiteralPath $sourcePath -Destination (Join-Path $directory 'Source/spell-icons-source.png')
        for ($i=0; $i -lt 6; $i++) {
            $entry = $set.icons[$i]
            $r = $set.rectangles[$i]
            $entry.status = if ($null -eq $entry.number) { 'unassigned' } else { 'assigned' }
            $entry.position = $i+1
            $entry.x=$r[0]; $entry.y=$r[1]; $entry.width=$r[2]; $entry.height=$r[3]
            $entry.paddingX=[int][Math]::Floor((512-$entry.width)/2)
            $entry.paddingY=[int][Math]::Floor((512-$entry.height)/2)
            $crop=$source.Clone([System.Drawing.Rectangle]::new($r[0],$r[1],$r[2],$r[3]),[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
            $output=[System.Drawing.Bitmap]::new(512,512,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
            $graphics=[System.Drawing.Graphics]::FromImage($output)
            $destination=Join-Path $directory $entry.file
            try {
                $graphics.Clear([System.Drawing.Color]::Black)
                $graphics.DrawImageUnscaled($crop,$entry.paddingX,$entry.paddingY)
                $output.Save($destination,[System.Drawing.Imaging.ImageFormat]::Png)
            } finally { $graphics.Dispose(); $output.Dispose(); $crop.Dispose() }
            $saved=[System.Drawing.Bitmap]::FromFile($destination)
            try {
                for ($y=0;$y -lt $entry.height;$y++) {
                    for ($x=0;$x -lt $entry.width;$x++) {
                        if ($saved.GetPixel($entry.paddingX+$x,$entry.paddingY+$y).ToArgb() -ne $source.GetPixel($entry.x+$x,$entry.y+$y).ToArgb()) { throw "Pixel mismatch: $destination" }
                    }
                }
            } finally { $saved.Dispose() }
            $entry.sha256=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
            Write-Output "$($set.directory)/$($entry.file): 512x512; source pixels verified; $($entry.status)"
        }
        @{source='Source/spell-icons-source.png';sourceSha256=(Get-FileHash -LiteralPath $sourcePath -Algorithm SHA256).Hash;outputSize=512;method='Exact frame crop, centred black padding, no resampling';icons=$set.icons} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $directory 'icons.json') -Encoding utf8
    } finally { $source.Dispose() }
}
