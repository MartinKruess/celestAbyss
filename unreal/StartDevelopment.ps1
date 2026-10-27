param(
    [ValidateSet('Login','Selection','Play')][string]$Mode = 'Selection',
    [string]$ProjectPath = 'E:\CelestAbyss_UE\CelestAbyss\CelestAbyss.uproject',
    [string]$EngineRoot = 'E:\Unreal_Engine_5.8\UE_5.8',
    [string]$AccountFile = '',
    [string]$CharacterName = ''
)
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path -LiteralPath $ProjectPath).Path
$projectRoot = Split-Path $project
if (!$AccountFile) { $AccountFile = Join-Path $projectRoot 'Saved\Local\TestAccount.json' }
if ($Mode -ne 'Login' -and !(Test-Path -LiteralPath $AccountFile)) { throw 'Local test account is missing. See docs/frontend-level.md.' }
$running = Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" | Where-Object { $_.CommandLine -like ('*' + $project + '*') -and $_.CommandLine -notmatch '\-server\b' }
if ($running) { throw 'Close this project editor before starting a development entry.' }
$previousMode = $env:CELEST_DEV_ENTRY_MODE
$previousAccount = $env:CELEST_DEV_ACCOUNT_FILE
$previousCharacter = $env:CELEST_DEV_CHARACTER
try {
    $env:CELEST_DEV_ENTRY_MODE = $Mode
    $env:CELEST_DEV_ACCOUNT_FILE = $AccountFile
    $env:CELEST_DEV_CHARACTER = $CharacterName
    $script = (Join-Path $PSScriptRoot 'DevelopmentEntry.py').Replace('\','/')
    $arguments = @('"' + $project + '"', '"/Game/Frontend/L_Frontend"', '-ExecCmds="py ' + $script + '"')
    Start-Process -FilePath (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList $arguments -WindowStyle Hidden | Out-Null
    Write-Output "Development entry started: $Mode. Play requires the local backend and Dedicated Server."
}
finally {
    $env:CELEST_DEV_ENTRY_MODE = $previousMode
    $env:CELEST_DEV_ACCOUNT_FILE = $previousAccount
    $env:CELEST_DEV_CHARACTER = $previousCharacter
}
