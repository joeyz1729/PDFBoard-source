param(
    [Parameter(Mandatory)][string]$OutputRoot,
    [Parameter(Mandatory)][string]$TestRoot
)
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $TestRoot) { throw 'Use a fresh test directory' }
$null = New-Item -ItemType Directory -Path $TestRoot
$products = [ordered]@{app='PDFBoard.exe'; updater='PDFBoardUpdater.exe'; 'plugin-probe'='PDFBoardCheck.exe'}
$sums = @()
foreach ($job in $products.Keys) {
    $record = Get-Content (Join-Path $OutputRoot "$job-build.json") -Raw | ConvertFrom-Json
    $file = Get-Item (Join-Path $OutputRoot $record.Product)
    $hash = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ($record.SourceCommit -ne $env:GITHUB_SHA -or $record.SourceDirty -or $hash -ne $record.SHA256) {
        throw "Build provenance mismatch for $job"
    }
    if ($job -eq 'app') {
        $version = $file.VersionInfo.ProductVersion
        if ($file.VersionInfo.ProductName -ne 'PDFBoard' -or $version -ne '1.0.1') { throw 'Unexpected application metadata' }
    }
    $sums += "$($products[$job])  $hash"
}
# Use the published 1.0.1 package only for runtime libraries and classroom resources.
$url = 'https://pdfboard-updates-1342954620.cos.ap-chongqing.myqcloud.com/downloads/candidates/1.0.1/7a083ed/PDFBoard-1.0.1-trial.zip'
$zip = Join-Path $TestRoot 'runtime.zip'
curl.exe --fail --silent --show-error --location --retry 3 --output $zip $url
if ($LASTEXITCODE -ne 0 -or (Get-FileHash $zip).Hash -ne '56578D700D4AB8BE8107E0CB0B8CD9771238EEBDE24AB1AAC7390E06DB181E4D') {
    throw 'Reference runtime download failed verification'
}
[IO.Compression.ZipFile]::ExtractToDirectory($zip,$TestRoot)
$runtime = Join-Path $TestRoot 'PDFBoard'
foreach ($job in $products.Keys) {
    $record = Get-Content (Join-Path $OutputRoot "$job-build.json") -Raw | ConvertFrom-Json
    $dest = Join-Path $runtime $products[$job]
    Copy-Item -LiteralPath (Join-Path $OutputRoot $record.Product) -Destination $dest -Force
    if ((Get-FileHash $dest).Hash -ne $record.SHA256) { throw "Unexpected executable at $dest" }
}
. (Join-Path $PSScriptRoot 'hardening-test-support.ps1')
$data = Join-Path $TestRoot 'lasso-test-data'
$null = New-Item -ItemType Directory -Path $data
Set-TestDataDirectory (Join-Path $runtime 'etc/PDFBoard.config') $data
$update = New-Item -ItemType Directory -Path (Join-Path $runtime '.pdfboard-update')
$token = [guid]::NewGuid().ToString()
@{state='starting'; version=$version; token=$token} | ConvertTo-Json | Set-Content (Join-Path $update.FullName 'transaction.json') -Encoding utf8NoBOM
$health = Join-Path $update.FullName 'health.json'
$env:Path = "$runtime;$env:SystemRoot\System32;$env:SystemRoot"
$env:QT_PLUGIN_PATH = $runtime
$env:QT_QPA_PLATFORM = 'offscreen'
$app = Start-Process (Join-Path $runtime 'PDFBoard.exe') -WorkingDirectory $runtime -ArgumentList "--pdfboard-update-probe=$token" -WindowStyle Hidden -PassThru
try {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    $confirmed = $false
    while (!$app.HasExited -and $timer.Elapsed.TotalSeconds -lt 60) {
        if (Test-Path -LiteralPath $health) {
            try { $ack = Get-Content $health -Raw | ConvertFrom-Json } catch { $ack = $null }
            if ($ack.token -eq $token -and $ack.version -eq $version) { $confirmed = $true; break }
        }
        Start-Sleep -Milliseconds 250
    }
    if (!$confirmed) { throw "Missing startup confirmation from compiled PDFBoard (exited=$($app.HasExited))" }
} finally {
    if (!$app.HasExited) { $app.Kill(); $app.WaitForExit() }
    $app.Dispose()
}
@("PDFBoard $version x64 confirmed startup using the 1.0.1 portable runtime.", "", '~~~text') + $sums + '~~~' |
    Add-Content $env:GITHUB_STEP_SUMMARY
