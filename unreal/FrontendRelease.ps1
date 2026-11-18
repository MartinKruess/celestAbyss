$ErrorActionPreference='Stop'
function Get-SlimePoisonAssetNames {
    return @('M_Slime_Poison.uasset','MI_Slime_Poison.uasset','M_Poison_Pigments.uasset','M_Poison_Air.uasset')
}
function Get-FrontendSourceHashes {
    $root=Split-Path $PSScriptRoot
    $paths=@(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Plugins/CelestFrontendApi/Source') -Recurse -File | ForEach-Object FullName)
    $paths+=Join-Path $PSScriptRoot 'Config/CelestProjectileCollision.ini'
    foreach($name in Get-SlimePoisonAssetNames){$paths+=Join-Path $PSScriptRoot ('FrontendApiHost/Content/Creatures/Slimes/Poison/'+$name)}
    $result=[ordered]@{}
    foreach($path in ($paths | Sort-Object)){$result[[IO.Path]::GetRelativePath($root,$path).Replace('\','/')]=(Get-FileHash -LiteralPath $path).Hash}
    return $result
}
function Get-FrontendReleaseHashes {
    $result=Get-FrontendSourceHashes
    foreach($name in @('UnrealEditor-CelestFrontendApi.dll','UnrealEditor-CelestFrontendApi.pdb','UnrealEditor.modules')){
        $path=Join-Path $PSScriptRoot ('FrontendApiHost/Binaries/Win64/'+$name)
        $result['binary/'+$name]=(Get-FileHash -LiteralPath $path).Hash
    }
    return $result
}
function Assert-FrontendHashes($Expected,$Actual) {
    if(($Expected | ConvertTo-Json -Compress -Depth 4) -cne ($Actual | ConvertTo-Json -Compress -Depth 4)){throw 'Source/binary hashes differ from the reviewed build or tests. Rebuild and rerun checks.'}
}
function Assert-FrontendBuild {
    $manifest=Get-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'tmp/frontend-build-manifest.json') -Raw | ConvertFrom-Json -AsHashtable
    $current=Get-FrontendReleaseHashes
    Assert-FrontendHashes $manifest.hashes $current
    return $current
}
function Write-FrontendTestProof([string]$Suite,$Before) {
    Assert-FrontendHashes $Before (Get-FrontendReleaseHashes)
    @{suite=$Suite;hashes=$Before;testedAtUtc=[DateTime]::UtcNow.ToString('o')} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) ('tmp/frontend-proof-'+$Suite+'.json'))
}
function Assert-FrontendRelease {
    $current=Assert-FrontendBuild
    foreach($suite in @('combat','http')) {
        $proof=Get-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) ('tmp/frontend-proof-'+$suite+'.json')) -Raw | ConvertFrom-Json -AsHashtable
        if($proof.suite -ne $suite){throw 'Unexpected test suite'}
        Assert-FrontendHashes $proof.hashes $current
    }
}
