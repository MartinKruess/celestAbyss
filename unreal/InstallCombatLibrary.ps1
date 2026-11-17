$ErrorActionPreference='Stop'
$stageRoot='D:\Projects\celestAbyss\tmp\CombatLibraryMigration'
$sourceRoot=[IO.Path]::GetFullPath((Join-Path $stageRoot 'Content'))
$targetRoot=[IO.Path]::GetFullPath('E:\CelestAbyss_UE\CelestAbyss\Content')
$validation=Get-Content -LiteralPath (Join-Path $stageRoot 'validation58.json') -Raw | ConvertFrom-Json
if($validation.errors.Count -ne 0){throw 'Staged validation failed.'}
$files=@(Get-ChildItem -LiteralPath $sourceRoot -Recurse -File)
if($validation.assets -ne @($files | Where-Object Extension -eq '.uasset').Count){throw 'Asset count changed after validation.'}
$entries=@()
# Complete preflight before writing anything. Existing differing assets are never replaced.
foreach($file in $files){
 $relative=$file.FullName.Substring($sourceRoot.Length+1)
 $target=[IO.Path]::GetFullPath((Join-Path $targetRoot $relative))
 if(!$target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid destination path.'}
 $hash=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
 $existing=Test-Path -LiteralPath $target
 if($existing -and (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $hash){throw ('Existing asset differs; no changes made: '+$relative)}
 $entries+=@([pscustomobject]@{relative=$relative;source=$file.FullName;target=$target;sha256=$hash;alreadyPresent=$existing})
}
foreach($entry in $entries){
 if(!$entry.alreadyPresent){
  New-Item -ItemType Directory -Path (Split-Path $entry.target) -Force | Out-Null
  Copy-Item -LiteralPath $entry.source -Destination $entry.target
 }
 if((Get-FileHash -LiteralPath $entry.target -Algorithm SHA256).Hash -ne $entry.sha256){throw ('Installed asset hash differs: '+$entry.relative)}
}
$report=[ordered]@{target=$targetRoot;assets=$validation.assets;files=$entries;megabytes=[math]::Round(($files | Measure-Object Length -Sum).Sum/1MB,2)}
$report | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $stageRoot 'installed.json')
Write-Output ('Installed '+$validation.assets+' validated assets, '+$report.megabytes+' MB. All hashes match; no existing differing assets replaced.')
