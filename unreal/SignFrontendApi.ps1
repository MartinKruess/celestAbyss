[CmdletBinding(DefaultParameterSetName='Sign')]
param(
    [string]$ConfigPath = (Join-Path $PSScriptRoot 'Signing.local.json'),
    [Parameter(ParameterSetName='Check')][switch]$CheckOnly,
    [Parameter(ParameterSetName='Verify')][switch]$VerifyOnly
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest

if(!(Test-Path -LiteralPath $ConfigPath -PathType Leaf)){
    throw 'Code signing is not configured. Create unreal/Signing.local.json from Signing.example.json with an existing trusted code-signing certificate. See docs/unreal-code-signing.md.'
}
$config=Get-Content -LiteralPath $ConfigPath -Raw|ConvertFrom-Json
foreach($field in @('certificateThumbprint','certificateStore','timestampUrl')){
    if(!$config.PSObject.Properties[$field] -or $config.$field -isnot [string] -or [string]::IsNullOrWhiteSpace($config.$field)){throw "Missing signing configuration: $field"}
}
$thumbprint=$config.certificateThumbprint.Replace(' ','').ToUpperInvariant()
if($thumbprint -notmatch '^[A-F0-9]{40}$'){throw 'certificateThumbprint must identify an existing certificate with its 40-character thumbprint.'}
if($config.certificateStore -cnotin @('CurrentUser','LocalMachine')){throw 'certificateStore must be CurrentUser or LocalMachine.'}
$timestamp=$null
if(![Uri]::TryCreate($config.timestampUrl,[UriKind]::Absolute,[ref]$timestamp) -or $timestamp.Scheme -notin @('http','https') -or $timestamp.UserInfo){throw 'timestampUrl must be an absolute HTTP(S) RFC 3161 URL without credentials.'}

$signTool=$null
if($config.PSObject.Properties['signToolPath'] -and ![string]::IsNullOrWhiteSpace($config.signToolPath)){
    $signTool=$config.signToolPath
}else{
    $sdkBin=Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
    if(Test-Path -LiteralPath $sdkBin){
        $versions=Get-ChildItem -LiteralPath $sdkBin -Directory|Where-Object {$_.Name -match '^\d+\.\d+\.\d+\.\d+$'}|Sort-Object { [version]$_.Name } -Descending
        foreach($version in $versions){$candidate=Join-Path $version.FullName 'x64\signtool.exe';if(Test-Path -LiteralPath $candidate -PathType Leaf){$signTool=$candidate;break}}
    }
}
if(!$signTool -or !(Test-Path -LiteralPath $signTool -PathType Leaf)){throw 'Windows SDK x64 signtool.exe was not found. Set signToolPath or install the Windows SDK.'}
$signTool=(Resolve-Path -LiteralPath $signTool).Path

if(!$VerifyOnly){
    $certificatePath='Cert:\'+$config.certificateStore+'\My\'+$thumbprint
    if(!(Test-Path -LiteralPath $certificatePath)){throw 'Configured code-signing certificate was not found in the selected My store.'}
    $certificate=Get-Item -LiteralPath $certificatePath
    if(!$certificate.HasPrivateKey){throw 'The configured code-signing certificate has no accessible private key. Connect the provider token or configure its signing identity.'}
    if($certificate.NotBefore -gt (Get-Date) -or $certificate.NotAfter -le (Get-Date)){throw 'The configured code-signing certificate is not currently valid.'}
    if(!($certificate.EnhancedKeyUsageList|Where-Object {$_.ObjectId -eq '1.3.6.1.5.5.7.3.3'})){throw 'The configured certificate does not have the Code Signing usage.'}
    if($certificate.Subject -eq $certificate.Issuer){throw 'A self-signed certificate is not a supported solution for this Smart App Control build.'}
    $chain=[Security.Cryptography.X509Certificates.X509Chain]::new()
    try{
        $chain.ChainPolicy.RevocationMode=[Security.Cryptography.X509Certificates.X509RevocationMode]::Online
        $chain.ChainPolicy.UrlRetrievalTimeout=[TimeSpan]::FromSeconds(15)
        if(!$chain.Build($certificate)){throw 'The code-signing certificate did not pass Windows trust/revocation validation.'}
    }finally{$chain.Dispose()}
}
if($CheckOnly){Write-Output 'Code-signing preflight passed.';return}

$binary=Join-Path $PSScriptRoot 'FrontendApiHost\Binaries\Win64\UnrealEditor-CelestFrontendApi.dll'
if(!(Test-Path -LiteralPath $binary -PathType Leaf)){throw 'Build output DLL is missing; nothing was signed.'}
$manifest=$binary+'.signing.json'
if(!$VerifyOnly){
    # Remove a previous success receipt before any mutation, so failures cannot leave a stale success marker.
    if(Test-Path -LiteralPath $manifest){Remove-Item -LiteralPath $manifest}
    $signArguments=@('sign','/sha1',$thumbprint,'/s','My','/fd','SHA256','/tr',$timestamp.AbsoluteUri,'/td','SHA256')
    if($config.certificateStore -ceq 'LocalMachine'){$signArguments+='/sm'}
    & $signTool @signArguments $binary
    if($LASTEXITCODE -ne 0){throw "Plugin signing or timestamping failed (exit $LASTEXITCODE). The build must not be installed."}
}
& $signTool verify /pa /all /tw $binary
if($LASTEXITCODE -ne 0){throw "Plugin signature verification failed (exit $LASTEXITCODE). The build must not be installed."}
$signature=Get-AuthenticodeSignature -LiteralPath $binary
if($signature.Status -ne 'Valid' -or !$signature.SignerCertificate -or $signature.SignerCertificate.Thumbprint -ne $thumbprint -or !$signature.TimeStamperCertificate){
    throw 'Plugin must have a valid signature from the configured signer and a verified timestamp.'
}
$hash=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
if(!$VerifyOnly){
    [ordered]@{file=[IO.Path]::GetFileName($binary);sha256=$hash;certificateThumbprint=$thumbprint;verifiedAtUtc=[DateTime]::UtcNow.ToString('o')}|ConvertTo-Json|Set-Content -LiteralPath $manifest -Encoding utf8
}
Write-Output "Plugin signature verified. SHA256: $hash"
