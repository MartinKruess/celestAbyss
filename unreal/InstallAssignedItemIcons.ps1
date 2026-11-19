param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Expected project not found'}
$running=Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($targetRoot)}
if($running){throw 'Close the editor and dedicated server before installing the plugin.'}
$manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UI/Icons/Items/assigned-icons.json') -Raw | ConvertFrom-Json
$report=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'FrontendApiHost/Saved/item-icons-import.json') -Raw | ConvertFrom-Json
if($report.count -ne $manifest.icons.Count){throw 'Import count mismatch'}
$log=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/item-icons-tests.log') -Raw
if($log -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.ItemIcons.AssignedAssets\}' -or $log -match 'Result=\{Fail\}') {throw 'Native item icon verification must pass before installation'}
$jobs=@()
foreach($icon in $manifest.icons){
 $entry=$report.icons | Where-Object {$_.source -eq $icon.source}
 if(!$entry -or $entry.sha256 -ne $icon.sha256 -or $entry.assetPath -ne $icon.assetPath){throw 'Imported texture differs from approved source'}
 $relative='Content/UI/Icons/Items/Assigned/'+$icon.assetName+'.uasset'
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/'+$relative));relative=$relative}
}
foreach($name in @('Public/CelestInventoryTypes.h','Private/CelestInventoryProtocol.cpp','Private/CelestItemIcons.h','Private/CelestAssignedItemIcons.inl','Private/CelestAssignedItemIconSources.inl','Private/CelestItemSlotWidget.cpp','Private/Tests/CelestItemIconTests.cpp')){
 $relative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$name
 $jobs+=@{source=(Join-Path $PSScriptRoot $relative);relative=$relative}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}
}
foreach($job in $jobs){if(!(Test-Path -LiteralPath $job.source)){throw 'Missing source'}
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid target path'}
}
$backupRoot=Join-Path $targetRoot ('Saved/ItemIconInstallBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 if(Test-Path -LiteralPath $job.target){$backup=Join-Path $backupRoot $job.relative;New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null;Copy-Item -LiteralPath $job.target -Destination $backup}
 New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
 Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 $hash=(Get-FileHash -LiteralPath $job.source).Hash
 if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw 'Copy verification failed'}
 $files+=@{path=$job.target;sha256=$hash}
}
$config=Join-Path $targetRoot 'Config/DefaultGame.ini';$text=[IO.File]::ReadAllText($config)
if(!$text.Contains('DirectoriesToAlwaysCook=(Path="/Game/UI/Icons/Items/Assigned")')){
 $backup=Join-Path $backupRoot 'Config/DefaultGame.ini';New-Item -ItemType Directory -Path (Split-Path $backup) -Force | Out-Null;Copy-Item -LiteralPath $config -Destination $backup
 $text+="`r`n[/Script/UnrealEd.ProjectPackagingSettings]`r`n+DirectoriesToAlwaysCook=(Path=`"/Game/UI/Icons/Items/Assigned`")`r`n"
 [IO.File]::WriteAllText($config,$text,[Text.UTF8Encoding]::new($false))
}
$catalog=Get-Content -LiteralPath (Join-Path $repoRoot 'data/item-images.json') -Raw | ConvertFrom-Json
@{projectRoot=$targetRoot;textures=$manifest.icons.Count;approvedItems=$catalog.assignments.Count;backupRoot=$backupRoot;files=$files;installedAtUtc=[DateTime]::UtcNow.ToString('o');nativeValidation='pending';visiblePIEVerified=$false} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $repoRoot 'ItemImages/unreal-installation.json') -Encoding utf8
Write-Output "Installed $($manifest.icons.Count) item textures and inventory rendering; backups: $backupRoot"
