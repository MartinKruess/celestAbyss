param(
    [string]$EngineRoot='E:/Unreal_Engine_5.8/UE_5.8',
    [string]$ProjectRoot='E:/CelestAbyss_UE/CelestAbyss',
    [string]$Python=(Join-Path $env:USERPROFILE '.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe')
)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
$hostProject=Join-Path $PSScriptRoot 'FrontendApiHost/FrontendApiHost.uproject'
$editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
Push-Location $repoRoot
try {
    & $Python scripts/assignReviewedSkillImages.py --apply
    if($LASTEXITCODE -ne 0){throw 'Skill image assignment failed'}
    & $Python scripts/exportUnrealSkillIcons.py
    if($LASTEXITCODE -ne 0){throw 'Skill image export failed'}
    Push-Location (Join-Path $EngineRoot 'Engine/Build/BatchFiles')
    try {
        & ./Build.bat UnrealEditor Win64 Development "-Project=$hostProject" -MaxParallelActions=2 -NoUBA -NoHotReloadFromIDE -WaitMutex *> (Join-Path $repoRoot 'tmp/skill-icons-build.log')
        if($LASTEXITCODE -ne 0){throw 'Unreal skill icon build failed'}
    } finally {Pop-Location}
    & $editor $hostProject -run=pythonscript "-script=$(Join-Path $PSScriptRoot 'ImportAssignedSkillIcons.py')" -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$(Join-Path $repoRoot 'tmp/skill-icons-import.log')" *> (Join-Path $repoRoot 'tmp/skill-icons-import.stdout.log')
    if($LASTEXITCODE -ne 0){throw 'Unreal texture import failed'}
    & (Join-Path $PSScriptRoot 'InstallAssignedSkillIcons.ps1') -ProjectRoot $ProjectRoot
    & $editor (Join-Path $ProjectRoot 'CelestAbyss.uproject') '-ExecCmds=Automation RunTests Celest.SkillIcons' '-TestExit=Automation Test Queue Empty' -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$(Join-Path $repoRoot 'tmp/skill-icons-installed-tests.log')" *> (Join-Path $repoRoot 'tmp/skill-icons-installed-tests.stdout.log')
    if($LASTEXITCODE -ne 0){throw 'Installed Unreal project validation failed'}
    $testLog=Get-Content -LiteralPath (Join-Path $repoRoot 'tmp/skill-icons-installed-tests.log') -Raw
    if(!$testLog.Contains('Result={Success} Name={AssignedAssets}')){throw 'Native skill icon test did not pass'}
    $statusPath=Join-Path $repoRoot 'SkillImages/unreal-installation.json'
    $status=Get-Content -LiteralPath $statusPath -Raw | ConvertFrom-Json
    foreach($file in $status.files){if((Get-FileHash -LiteralPath $file.path -Algorithm SHA256).Hash -ne $file.sha256){throw "Installed file hash mismatch: $($file.path)"}}
    $status.nativeValidation='passed'
    $status | Add-Member -Force -NotePropertyName nativeTest -NotePropertyValue 'Celest.SkillIcons.AssignedAssets'
    $status | Add-Member -Force -NotePropertyName nativeTestLog -NotePropertyValue 'tmp/skill-icons-installed-tests.log'
    $status | Add-Member -Force -NotePropertyName visiblePIEVerified -NotePropertyValue $false
    $status | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $statusPath -Encoding utf8
    & $Python scripts/assignReviewedSkillImages.py --apply
    if($LASTEXITCODE -ne 0){throw 'Final coverage report failed'}
    & $Python scripts/renderSkillImageReview.py
    if($LASTEXITCODE -ne 0){throw 'Contact sheet rendering failed'}
    Write-Output "SUCCESS: $($status.count) skill icons installed and natively verified in the actual Unreal project."
} finally {Pop-Location}
