param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
Push-Location $repoRoot
try { & node scripts/buildSkillLearningFixtures.js; if($LASTEXITCODE -ne 0){throw 'Learning fixture generation failed'} } finally { Pop-Location }
$tests=@('Celest.Skills.FractionalPrerequisites','Celest.FrontendApi.PlayContract','Celest.FrontendApi.SkillTooltip','Celest.FrontendApi.CharacterStats','Celest.AutoAttack.Melee','Celest.AutoAttack.Timing')
$log=Join-Path $repoRoot 'tmp/skill-learning-native.log'
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') (Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject') ('-ExecCmds=Automation RunTests '+($tests -join '+')) "-CelestLearningFixtures=$repoRoot/tmp/skill-learning-fixtures.json" '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/skill-learning-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Learning test process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}'){throw 'Learning regression failed'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing passed test: $test"}}
Write-Output 'Fractional prerequisites, all class admissions, dynamic tooltips and selected regressions passed.'
