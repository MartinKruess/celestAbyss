param([string]$TargetRoot = 'E:/CelestAbyss_UE/CelestAbyss')
$ErrorActionPreference = 'Stop'
$TargetRoot = (Resolve-Path -LiteralPath $TargetRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $TargetRoot 'CelestAbyss.uproject'))) { throw 'Unexpected game project.' }
$running = @(Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe' OR Name = 'UnrealEditor-Cmd.exe'" |
    Where-Object { $_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($TargetRoot, [StringComparison]::OrdinalIgnoreCase) })
if ($running.Count) { throw 'Close the game editor and Dedicated before installing.' }
. (Join-Path $PSScriptRoot 'FrontendRelease.ps1')
Assert-FrontendRelease
$reports = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'AnimationWork/Rogue/runtime-bindings.json') -Raw | ConvertFrom-Json)
if ((($reports.skill | Sort-Object) -join ',') -ne '17,20,65,70,90,92,115') { throw 'Unexpected Rogue runtime selection.' }
$backup = Join-Path $TargetRoot ('Saved/RogueSkillBindingsBackup/' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$jobs = @(foreach ($report in $reports) {
    if ($report.asset -cne ('/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_{0:000}_Game' -f [int]$report.skill)) {
        throw 'Unexpected runtime asset path.'
    }
    $relative = 'Content/' + $report.asset.Substring(6) + '.uasset'
    $source = Join-Path $PSScriptRoot ('FrontendApiHost/' + $relative)
    @{source=$source; target=(Join-Path $TargetRoot $relative); backup=(Join-Path $backup $relative);
      sha256=(Get-FileHash -LiteralPath $source).Hash}
})
$config = Join-Path $TargetRoot 'Config/DefaultGame.ini'
$cook = '+DirectoriesToAlwaysCook=(Path="/Game/Combat/Animations/Rogue/Skills")'
$settings = Get-Content -LiteralPath $config
# Source/binary installation retains the shared release gate and backup rules.
& (Join-Path $PSScriptRoot 'InstallFrontendPlugin.ps1') -TargetRoot $TargetRoot
foreach ($job in $jobs) {
    if (Test-Path -LiteralPath $job.target) {
        New-Item -ItemType Directory -Path (Split-Path $job.backup) -Force | Out-Null
        Copy-Item -LiteralPath $job.target -Destination $job.backup
    }
    New-Item -ItemType Directory -Path (Split-Path $job.target) -Force | Out-Null
    Copy-Item -LiteralPath $job.source -Destination $job.target -Force
    if ((Get-FileHash -LiteralPath $job.target).Hash -ne $job.sha256) { throw 'Installed Rogue clip differs.' }
}
if ($cook -notin $settings) {
    New-Item -ItemType Directory -Path (Join-Path $backup 'Config') -Force | Out-Null
    Copy-Item -LiteralPath $config -Destination (Join-Path $backup 'Config/DefaultGame.ini')
    Add-Content -LiteralPath $config -Value @('', '[/Script/UnrealEd.ProjectPackagingSettings]', $cook)
}
@{backup=$backup; files=$jobs; installedAtUtc=[DateTime]::UtcNow.ToString('o')} |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'tmp/rogue-skill-bindings-installed.json')
Write-Output "Verified seven Rogue gameplay clips. Backup: $backup"
