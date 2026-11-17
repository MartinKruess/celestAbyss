param([string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
Push-Location $repoRoot
try {
    foreach($fixture in @('buildBuffRuntimeFixtures','buildSkillLearningFixtures','buildHealingRuntimeFixtures','buildDebuffRuntimeFixtures','buildHunterRuntimeFixtures')) {
        & node ('scripts/'+$fixture+'.js')
        if($LASTEXITCODE -ne 0){throw ('Fixture generation failed: '+$fixture)}
    }
} finally {Pop-Location}
$tests=@('Celest.Skills.BatchArea','Celest.Healing.Execution','Celest.BuffCatalog.Execution','Celest.Skills.PhysicalArea','Celest.Skills.Stealth','Celest.Debuffs.Targets','Celest.Healing.Visuals','Celest.BuffStrip.Display')
$log=Join-Path $repoRoot 'tmp/audit-fixes-native.log'
$project=Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject'
& (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') $project ('-ExecCmds=Automation RunTests '+($tests -join '+')) "-CelestBuffFixtures=$repoRoot/tmp/batch-buff-runtime-fixtures.json" "-CelestLearningFixtures=$repoRoot/tmp/skill-learning-fixtures.json" "-CelestHealingFixtures=$repoRoot/tmp/healing-runtime-fixtures.json" "-CelestDebuffFixtures=$repoRoot/tmp/debuff-runtime-fixtures.json" "-CelestHunterFixtures=$repoRoot/tmp/hunter-runtime-fixtures.json" "-CelestHunterEffectsFixtures=$repoRoot/tmp/hunter-effect-fixtures.json" '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$log" *> (Join-Path $repoRoot 'tmp/audit-fixes-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Native audit regression process failed'}
$text=Get-Content -LiteralPath $log -Raw
if($text -match 'Result=\{Fail\}'){throw 'Native audit regression failed'}
foreach($test in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw ('Missing success: '+$test)}}
Write-Output ('All '+$tests.Count+' native audit regression groups passed.')
