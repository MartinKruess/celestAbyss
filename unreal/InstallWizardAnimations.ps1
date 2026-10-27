$ErrorActionPreference='Stop'
$stage='D:\Projects\celestAbyss\tmp\WizardAnimationReview'
$sourceRoot=Join-Path $stage 'Content\Combat\Animations\Wizard'
$targetRoot='E:\CelestAbyss_UE\CelestAbyss\Content\Combat\Animations\Wizard'
$report=Get-Content -LiteralPath (Join-Path $stage 'validated.json') -Raw | ConvertFrom-Json
$files=@(Get-ChildItem -LiteralPath $sourceRoot -Filter '*.uasset' -File)
if($report.animations.Count -ne 33 -or $files.Count -ne 33){throw 'Wizard validation/count mismatch.'}
$manifest=@()
foreach($file in $files){
 $target=Join-Path $targetRoot $file.Name
 $hash=(Get-FileHash -LiteralPath $file.FullName).Hash
 if((Test-Path -LiteralPath $target) -and (Get-FileHash -LiteralPath $target).Hash -ne $hash){throw ('Existing animation differs: '+$file.Name)}
 $manifest+=@([pscustomobject]@{source=$file.FullName;target=$target;sha256=$hash})
}
New-Item -ItemType Directory -Path $targetRoot -Force | Out-Null
foreach($entry in $manifest){
 if(!(Test-Path -LiteralPath $entry.target)){Copy-Item -LiteralPath $entry.source -Destination $entry.target}
 if((Get-FileHash -LiteralPath $entry.target).Hash -ne $entry.sha256){throw 'Installed animation hash differs.'}
}
$manifest | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $stage 'installed.json')
Write-Output 'Installed 33 baked Wizard animations only. No source character, materials, maps or other game assets changed.'
