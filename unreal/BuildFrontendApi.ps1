param(
    [string]$EngineRoot = 'E:\Unreal_Engine_5.8\UE_5.8',
    [string]$SigningConfig = (Join-Path $PSScriptRoot 'Signing.local.json'),
    [switch]$RequireSigning
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'FrontendRelease.ps1')
$buildSources=Get-FrontendSourceHashes
$buildTool = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$hostProject = Join-Path $PSScriptRoot 'FrontendApiHost\FrontendApiHost.uproject'
if (-not (Test-Path -LiteralPath $buildTool)) { throw 'Unreal Build.bat was not found.' }
# Local development does not require buying a certificate. A configured or
# explicitly requested signer must nevertheless pass preflight before building.
$signBuild=$RequireSigning -or $PSBoundParameters.ContainsKey('SigningConfig') -or (Test-Path -LiteralPath $SigningConfig)
if($signBuild){& (Join-Path $PSScriptRoot 'SignFrontendApi.ps1') -ConfigPath $SigningConfig -CheckOnly}
else{Write-Output 'No signing identity configured: local development build will be unsigned. Windows application-control policy still applies.'}
# Build only the editor module, with limited parallelism on this machine.
& $buildTool UnrealEditor Win64 Development "-Project=$hostProject" -MaxParallelActions=2 -NoUBA -NoHotReloadFromIDE -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Frontend API compilation failed (exit $LASTEXITCODE)." }
if($signBuild){
    & (Join-Path $PSScriptRoot 'SignFrontendApi.ps1') -ConfigPath $SigningConfig
    Write-Output 'Frontend API build and Authenticode verification succeeded. Run the native tests before installing.'
}else{Write-Output 'Unsigned local development build succeeded. Run the native tests before installing.'}

Assert-FrontendHashes $buildSources (Get-FrontendSourceHashes)
@{hashes=(Get-FrontendReleaseHashes);builtAtUtc=[DateTime]::UtcNow.ToString("o")} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) "tmp/frontend-build-manifest.json")
