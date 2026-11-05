$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$target='E:/CelestAbyss_UE/CelestAbyss'
$log=Get-Content "$repo/tmp/knight-runtime-native.log" -Raw
foreach($name in @('Celest.ShieldSkills.Execution','Celest.AutoAttack.Melee','Celest.Animation.WeaponLocomotion','Celest.Skills.Stealth')) {
    if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')) {throw "Missing success: $name"}
}
$running=Get-CimInstance Win32_Process | Where-Object {$_.Name -in @('UnrealEditor.exe','UnrealEditor-Cmd.exe') -and $_.CommandLine -like '*CelestAbyss_UE*'}
if($running){throw 'Close target editor and dedicated before installation'}
$backup=Join-Path $target ('Saved/KnightPresentationBackup/'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
$jobs=@()
foreach($name in @('Public/CelestKnightPose.h','Private/CelestKnightWeapons.cpp','Private/CelestCharacter.cpp','Private/CelestArrowAttacks.cpp','Private/CelestBreathing.cpp','Private/Tests/CelestShieldSkillsTests.cpp','Private/Tests/CelestBreathingTests.cpp')) {
    $rel='Plugins/CelestFrontendApi/Source/CelestFrontendApi/'+$name
    $jobs+=@{source=Join-Path $PSScriptRoot $rel;relative=$rel}
}
foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')) {
    $jobs+=@{source=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name);relative='Plugins/CelestFrontendApi/Binaries/Win64/'+$name}
}
foreach($job in $jobs) {
    $dest=Join-Path $target $job.relative
    if(Test-Path -LiteralPath $dest) {
        $saved=Join-Path $backup $job.relative
        New-Item -ItemType Directory -Path (Split-Path $saved) -Force|Out-Null
        Copy-Item -LiteralPath $dest -Destination $saved
    }
    New-Item -ItemType Directory -Path (Split-Path $dest) -Force|Out-Null
    Copy-Item -LiteralPath $job.source -Destination $dest -Force
    if((Get-FileHash -LiteralPath $job.source).Hash -ne (Get-FileHash -LiteralPath $dest).Hash){throw 'Hash mismatch'}
}
Write-Output "Knight presentation installed with hash verification. Backup: $backup"
