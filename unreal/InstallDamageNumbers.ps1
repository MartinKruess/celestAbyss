param([string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$targetRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
if(!(Test-Path -LiteralPath (Join-Path $targetRoot 'CelestAbyss.uproject'))){throw 'Unexpected project root'}
$running=@(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object {$_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($targetRoot)})
if($running.Count){throw 'Save and close the editor and dedicated server before installing'}
$log=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/damage-numbers-native.log') -Raw
foreach($test in @('Celest.DamageNumbers.Targets','Celest.Death.Creature','Celest.ProjectileSkills.Execution','Celest.Arrow.Execution')){
 if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing passed test: $test"}
}
if($log -match 'Result=\{Fail\}'){throw 'Native test failure'}
$sources=@('Public/CelestDamageNumbers.h','Public/CelestDamagePreviewTarget.h','Public/CelestDamagePreviewArea.h','Public/CelestCreature.h','Public/CelestPlayerController.h',
 'Private/CelestDamageNumbers.cpp','Private/CelestDamagePreviewTarget.cpp','Private/CelestDamagePreviewArea.cpp','Private/CelestCreature.cpp','Private/CelestTrainingTarget.cpp','Private/CelestPlayerController.cpp','Private/CelestPlayerState.cpp','Private/CelestGameMode.cpp','Private/CelestItemSlotWidget.cpp','Private/Tests/CelestDamageNumberTests.cpp')
$jobs=@()
foreach($source in $sources){$relative='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$source;$jobs+=@{source=(Join-Path $PSScriptRoot $relative);relative=$relative}}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
 $jobs+=@{source=(Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name));relative=('Plugins/CelestFrontendApi/Binaries/Win64/'+$name)}
}
foreach($job in $jobs){
 if(!(Test-Path -LiteralPath $job.source)){throw 'Source missing'}
 $job.target=[IO.Path]::GetFullPath((Join-Path $targetRoot $job.relative))
 if(!$job.target.StartsWith($targetRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Target outside project'}
}
$backup=Join-Path $targetRoot ('Saved/DamageNumbersBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$files=@()
foreach($job in $jobs){
 if(Test-Path -LiteralPath $job.target){$saved=Join-Path $backup $job.relative;New-Item -ItemType Directory -Path (Split-Path $saved) -Force | Out-Null;Copy-Item -LiteralPath $job.target -Destination $saved}
 New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
 Copy-Item -LiteralPath $job.source -Destination $job.target -Force
 $hash=(Get-FileHash -LiteralPath $job.source).Hash
 if((Get-FileHash -LiteralPath $job.target).Hash -ne $hash){throw 'Installed hash differs'}
 $files+=@{path=$job.target;sha256=$hash}
}
@{backup=$backup;files=$files;installedAtUtc=[DateTime]::UtcNow.ToString('o');personalReview='pending'} | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $repoRoot 'tmp/damage-numbers-installed.json') -Encoding utf8
Write-Output "Damage numbers and white item counts installed; backup: $backup"
