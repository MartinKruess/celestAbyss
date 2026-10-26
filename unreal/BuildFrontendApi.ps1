param(
    [string]$EngineRoot = 'E:\Unreal_Engine_5.8\UE_5.8'
)
$ErrorActionPreference = 'Stop'
$buildTool = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$hostProject = Join-Path $PSScriptRoot 'FrontendApiHost\FrontendApiHost.uproject'
if (-not (Test-Path -LiteralPath $buildTool)) { throw 'Unreal Build.bat was not found.' }
# Build only the editor module, with limited parallelism on this machine.
& $buildTool UnrealEditor Win64 Development "-Project=$hostProject" -MaxParallelActions=2 -NoUBA -NoHotReloadFromIDE -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Frontend API compilation failed (exit $LASTEXITCODE)." }
