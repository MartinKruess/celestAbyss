param([string]$EngineRoot = 'E:\Unreal_Engine_5.8\UE_5.8', [string]$StatProfilePath = '')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path $PSScriptRoot
$testOutput = Join-Path $repoRoot 'tmp'
New-Item -ItemType Directory -Path $testOutput -Force | Out-Null
$portFile = Join-Path $testOutput ('frontend-fixture-' + [guid]::NewGuid().ToString('N') + '.port')
$fixtureScript = Join-Path $PSScriptRoot 'TestFrontendFixture.mjs'
$previousDedicatedKey = $env:CELEST_DEDICATED_API_KEY
$previousBackendUrl = $env:CELEST_BACKEND_URL
$fixture = Start-Process -FilePath (Get-Command node).Source -ArgumentList @('"' + $fixtureScript + '"', '"' + $portFile + '"') -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $testOutput 'frontend-fixture.stdout.log') -RedirectStandardError (Join-Path $testOutput 'frontend-fixture.stderr.log')
try {
    $deadline = (Get-Date).AddSeconds(15)
    while (-not (Test-Path -LiteralPath $portFile)) {
        if ($fixture.HasExited -or (Get-Date) -gt $deadline) { throw 'Synthetic HTTP fixture did not start.' }
        Start-Sleep -Milliseconds 100
    }
    $fixturePort = [int](Get-Content -LiteralPath $portFile)
    $env:CELEST_DEDICATED_API_KEY = 'fixture-dedicated-service-key-123456789'
    $env:CELEST_BACKEND_URL = "http://127.0.0.1:$fixturePort"
    $editorCmd = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $hostProject = Join-Path $PSScriptRoot 'FrontendApiHost\FrontendApiHost.uproject'
    $profileArguments = @()
    if ($StatProfilePath) { $profileArguments += "-CelestStatProfileFile=$StatProfilePath" }
    & $editorCmd $hostProject '-ExecCmds=Automation RunTests Celest.FrontendApi' '-TestExit=Automation Test Queue Empty' "-CelestFrontendFixturePort=$fixturePort" @profileArguments -NullRHI -unattended -nosound -nop4 -nosplash "-abslog=$testOutput\frontend-api-tests.log" *> (Join-Path $testOutput 'frontend-api-tests.stdout.log')
    $nativeExit = $LASTEXITCODE
    $report = Invoke-RestMethod "http://127.0.0.1:$fixturePort/fixture-report"
    $report | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $testOutput 'frontend-fixture-report.json')
    if ($nativeExit -ne 0) { throw "Native tests failed (exit $nativeExit)." }
    # Unreal's TestExit may return zero even when an automation assertion fails.
    $automationLog = Get-Content -LiteralPath (Join-Path $testOutput 'frontend-api-tests.log')
    if (($automationLog | Select-String 'Test Completed. Result=\{Fail\}').Count -gt 0 -or ($automationLog | Select-String 'Test Completed. Result=\{Success\}').Count -ne 12) { throw 'Native automation results contain a failure or missing test.' }
    if ($report.calls -ne 18 -or $report.failures.Count -ne 0 -or $report.rosterCount -ne 0 -or -not $report.released -or $report.saveSequence -ne 3) { throw 'Synthetic HTTP contract did not pass all expected requests.' }
    Write-Output 'Twelve native tests passed, including skill tooltip rank previews and requirement colors; 18 isolated HTTP requests including stats admission, save recovery, final save and logout. No game or live database used.'
}
finally {
    $env:CELEST_DEDICATED_API_KEY = $previousDedicatedKey
    $env:CELEST_BACKEND_URL = $previousBackendUrl
    if (-not $fixture.HasExited) { Stop-Process -Id $fixture.Id }
    if (Test-Path -LiteralPath $portFile) { Remove-Item -LiteralPath $portFile }
}
