param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$log=Join-Path $repoRoot 'tmp/damage-numbers-native.log'
$tests=@('Celest.DamageNumbers.Targets','Celest.Death.Creature','Celest.FrontendApi.CharacterStats','Celest.InventorySlice.Core','Celest.ProjectileSkills.Execution','Celest.Arrow.Execution')
$hunterFixtures=Join-Path $repoRoot 'tmp/hunter-runtime-fixtures.json'
if(!(Test-Path -LiteralPath $hunterFixtures)){throw 'Missing hunter runtime fixtures; do not silently skip arrow execution checks'}
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') ('-ExecCmds=Automation RunTests '+($tests -join '+')) "-CelestHunterFixtures=$hunterFixtures" '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/damage-numbers-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Native test process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}' -or $text -notmatch 'Result=\{Success\}[^\r\n]*Path=\{Celest.DamageNumbers.Targets\}'){throw 'Native damage-number checks failed or missing'}
foreach($test in $tests){
 if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing regression result: $test"}
}
Write-Output 'Damage-number fixtures and combat regression checks passed.'
