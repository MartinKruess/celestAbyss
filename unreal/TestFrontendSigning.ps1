$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$fixture=Join-Path $root ('tmp\signing-checks-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixture|Out-Null
$signingScript=Join-Path $PSScriptRoot 'SignFrontendApi.ps1'
$binary=Join-Path $PSScriptRoot 'FrontendApiHost\Binaries\Win64\UnrealEditor-CelestFrontendApi.dll'
$beforeHash=if(Test-Path -LiteralPath $binary){(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash}else{$null}
$script:checks=0
function ExpectFailure([string]$Label,[scriptblock]$Action,[string]$Expected){
    $caught=$null
    try{& $Action *> (Join-Path $fixture ($Label+'.log'))}catch{$caught=$_.Exception.Message}
    if(!$caught -or $caught -notmatch $Expected){throw "Failed negative check '$Label': $caught"}
    $script:checks++
}
function Config([string]$Name,[hashtable]$Values){
    $path=Join-Path $fixture ($Name+'.json')
    $Values|ConvertTo-Json|Set-Content -LiteralPath $path -Encoding utf8
    return $path
}
$base=@{certificateThumbprint=('0'*40);certificateStore='CurrentUser';timestampUrl='http://timestamp.digicert.com';signToolPath=''}
$missing=Join-Path $fixture 'not-configured.json'
ExpectFailure 'missing-config' {& $signingScript -ConfigPath $missing -CheckOnly} 'Code signing is not configured'
$path=Config 'missing-field' @{}
ExpectFailure 'missing-field' {& $signingScript -ConfigPath $path -CheckOnly} 'Missing signing configuration'
$values=$base.Clone();$values.certificateThumbprint='not-a-thumbprint';$path=Config 'invalid-thumbprint' $values
ExpectFailure 'invalid-thumbprint' {& $signingScript -ConfigPath $path -CheckOnly} '40-character thumbprint'
$values=$base.Clone();$values.certificateStore='Root';$path=Config 'invalid-store' $values
ExpectFailure 'invalid-store' {& $signingScript -ConfigPath $path -CheckOnly} 'certificateStore must be'
$values=$base.Clone();$values.timestampUrl='file:///C:/timestamp';$path=Config 'invalid-timestamp' $values
ExpectFailure 'invalid-timestamp' {& $signingScript -ConfigPath $path -CheckOnly} 'absolute HTTP\(S\)'
$values=$base.Clone();$values.signToolPath=Join-Path $fixture 'missing-signtool.exe';$path=Config 'missing-tool' $values
ExpectFailure 'missing-tool' {& $signingScript -ConfigPath $path -CheckOnly} 'signtool.exe was not found'
$path=Config 'missing-certificate' $base
ExpectFailure 'missing-certificate' {& $signingScript -ConfigPath $path -CheckOnly} 'certificate was not found'

# Explicit/required signing must stop at preflight before starting the compiler.
$engine=Join-Path $fixture 'EngineRoot'
$batchFolder=Join-Path $engine 'Engine\Build\BatchFiles'
New-Item -ItemType Directory -Path $batchFolder -Force|Out-Null
@'
@echo off
> "%~dp0build-started.marker" echo started
exit /b 93
'@|Set-Content -LiteralPath (Join-Path $batchFolder 'Build.bat') -Encoding ascii
ExpectFailure 'build-stops-before-compiler' {& (Join-Path $PSScriptRoot 'BuildFrontendApi.ps1') -EngineRoot $engine -SigningConfig $missing} 'Code signing is not configured'
if(Test-Path -LiteralPath (Join-Path $batchFolder 'build-started.marker')){throw 'Compiler ran even though signing was unavailable.'}
ExpectFailure 'required-signing-stops-before-compiler' {& (Join-Path $PSScriptRoot 'BuildFrontendApi.ps1') -EngineRoot $engine -RequireSigning} 'Code signing is not configured'
if(Test-Path -LiteralPath (Join-Path $batchFolder 'build-started.marker')){throw 'Compiler ran despite required missing signing identity.'}
if(!(Test-Path -LiteralPath (Join-Path $PSScriptRoot 'Signing.local.json'))){
    ExpectFailure 'unsigned-development-starts-compiler' {& (Join-Path $PSScriptRoot 'BuildFrontendApi.ps1') -EngineRoot $engine} 'compilation failed \(exit 93\)'
    if(!(Test-Path -LiteralPath (Join-Path $batchFolder 'build-started.marker'))){throw 'Unsigned local development did not start the fixture compiler.'}
}
if($beforeHash -and (Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash -ne $beforeHash){throw 'Negative signing checks changed the prepared DLL.'}
Write-Output "$script:checks signing/build checks passed; explicit signing fails closed, local development can compile unsigned, and the prepared DLL is unchanged. Actual signing/load tests still require the relevant Windows trust prerequisites."
