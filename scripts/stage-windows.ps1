param(
    [string]$RuntimeSource = 'C:\Program Files\OpenBoard',
    [string]$Destination = '',
    [string]$DataDirectory = '',
    [switch]$UseDefaultDataDirectory,
    [switch]$ReleaseCandidate,
    [string]$BuildProfile=''
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$workspaceRoot = Split-Path $projectRoot -Parent
if (!$Destination) { $Destination = Join-Path $workspaceRoot 'PDFBoard' }
if (!$DataDirectory) { $DataDirectory = Join-Path $workspaceRoot 'preview-data' }
if ($ReleaseCandidate -and (!$UseDefaultDataDirectory -or (Test-Path -LiteralPath $Destination))) { throw 'Release candidates require default data paths and a new destination.' }
$binary = Join-Path $projectRoot 'build\win32\release\product\OpenBoard.exe'
$updater = Join-Path $projectRoot 'build\updater\PDFBoardUpdater.exe'
$pluginProbe = Join-Path $projectRoot 'build\plugin-probe\PDFBoardCheck.exe'
$compilerRuntime = Join-Path $workspaceRoot '.tools\VSBuildTools\VC\Redist\MSVC\14.44.35112\x64\Microsoft.VC143.CRT'
$redist = Join-Path $workspaceRoot '.tools\VSBuildTools\VC\Redist\MSVC\14.44.35112\vc_redist.x64.exe'
if($BuildProfile) {
    . (Join-Path $PSScriptRoot 'build-profile.ps1')
    $cfg=Read-PDFBoardBuildProfile $BuildProfile
    if(!$PSBoundParameters.ContainsKey('Destination') -or (Test-Path -LiteralPath $Destination)) { throw 'Profile staging requires an explicit new destination.' }
    if($PSBoundParameters.ContainsKey('RuntimeSource') -and [IO.Path]::GetFullPath($RuntimeSource).TrimEnd('\','/') -ne $cfg.RuntimeSource) { throw 'Runtime source differs from the profile.' }
    $RuntimeSource=$cfg.RuntimeSource
    $binary=Join-Path $cfg.OutputRoot 'products/app/win32/release/product/OpenBoard.exe'
    $updater=Join-Path $cfg.OutputRoot 'products/updater/PDFBoardUpdater.exe'
    $pluginProbe=Join-Path $cfg.OutputRoot 'products/plugin-probe/PDFBoardCheck.exe'
    $compilerRuntime=$cfg.CompilerRuntime
    $redist=$cfg.Redistributable
    $buildCommit=(& git -C $projectRoot rev-parse HEAD).Trim()
    if($LASTEXITCODE -ne 0){throw 'Cannot resolve source commit'}
    foreach($entry in @(@('app',$binary),@('updater',$updater),@('plugin-probe',$pluginProbe))){
        $record=Get-Content -LiteralPath (Join-Path $cfg.OutputRoot ($entry[0]+'-build.json')) -Raw | ConvertFrom-Json
        if($record.BuildProfileSHA256 -ne $cfg.ProfileSHA256 -or $record.SourceCommit -ne $buildCommit -or $record.SHA256 -ne (Get-FileHash -LiteralPath $entry[1]).Hash){throw 'Product does not match its source/build record. Rebuild.'}
        if($ReleaseCandidate -and $record.SourceDirty){throw 'Candidate binary was built from uncommitted source. Rebuild after committing.'}
        if($entry[0] -eq 'app'){$appBuild=$record}
        elseif($record.SourceInputSHA256 -ne $appBuild.SourceInputSHA256){throw 'Products were built from different source snapshots.'}
    }
    $dependencyRecord=Get-Content -LiteralPath $cfg.RuntimeManifest -Raw | ConvertFrom-Json
    if($dependencyRecord.QtVersion -ne $cfg.QtVersion -or !$dependencyRecord.Compatibility -or $dependencyRecord.Compatibility.MinimumWindowsBuild -lt 14393 -or $dependencyRecord.Macro -ne 'QT_WIN_SERVER_2016_COMPAT'){throw 'Missing or contradictory compatibility runtime record.'}
    foreach($required in @('Qt6Core.dll','Qt6Gui.dll','Qt6Widgets.dll','platforms/qwindows.dll')){
        if(@($dependencyRecord.Files | Where-Object {$_.Path.Replace('\','/') -eq $required}).Count -ne 1){throw 'Runtime manifest is missing a unique required Qt binary.'}
    }
    foreach($file in $dependencyRecord.Files){
        $path=[IO.Path]::GetFullPath((Join-Path $RuntimeSource $file.Path))
        if(!$path.StartsWith($RuntimeSource+'\',[StringComparison]::OrdinalIgnoreCase) -or (Get-FileHash -LiteralPath $path).Hash -ne $file.SHA256){throw 'Runtime dependency differs from its manifest.'}
    }
}
$resolvedSource=[IO.Path]::GetFullPath($RuntimeSource).TrimEnd('\','/')
$resolvedDestination=[IO.Path]::GetFullPath($Destination).TrimEnd('\','/')
if($resolvedSource -eq $resolvedDestination -or $resolvedDestination.StartsWith($resolvedSource+'\',[StringComparison]::OrdinalIgnoreCase) -or $resolvedSource.StartsWith($resolvedDestination+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Staging destination and runtime source must not contain one another.'}
if (!(Test-Path -LiteralPath $binary)) { throw 'Build the application first.' }
if (!(Test-Path -LiteralPath (Join-Path $RuntimeSource 'Qt6Core.dll'))) { throw 'OpenBoard 1.7.7 runtime is required for this development package.' }
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
if (!$UseDefaultDataDirectory) { New-Item -ItemType Directory -Force -Path $DataDirectory | Out-Null }
# Preserve upstream resources and notices; internal module removal is a later phase.
Get-ChildItem -LiteralPath $RuntimeSource | Where-Object { $_.Name -notin @('OpenBoard.exe', 'unins000.exe', 'unins000.dat', 'poppler-cpp.dll', '测试说明.txt') -and $_.Extension -notin @('.lib','.exp') } | Copy-Item -Destination $Destination -Recurse -Force
# The unused upstream poppler-cpp wrapper depends on a separate iconv DLL.
$unusedWrapper = Join-Path $Destination 'poppler-cpp.dll'
if (Test-Path -LiteralPath $unusedWrapper) { Remove-Item -LiteralPath $unusedWrapper }
Copy-Item -LiteralPath $binary -Destination (Join-Path $Destination 'PDFBoard.exe') -Force
if (!(Test-Path -LiteralPath $updater)) { throw 'Build the independent updater first.' }
Copy-Item -LiteralPath $updater -Destination $Destination -Force
Copy-Item -LiteralPath (Join-Path $projectRoot 'scripts\update\RecoverUpdate.cmd') -Destination $Destination -Force
if (!(Test-Path -LiteralPath $compilerRuntime)) { throw 'MSVC x64 redistributable runtime is required.' }
Get-ChildItem -LiteralPath $compilerRuntime -Filter '*.dll' | Copy-Item -Destination $Destination -Force
$signature = Get-AuthenticodeSignature -LiteralPath $redist
if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft Corporation') { throw 'Microsoft runtime installer signature is not valid.' }
New-Item -ItemType Directory -Force -Path (Join-Path $Destination 'Support') | Out-Null
Copy-Item -LiteralPath $redist -Destination (Join-Path $Destination 'Support\vc_redist.x64.exe') -Force
Get-ChildItem -LiteralPath (Join-Path $projectRoot 'scripts\portable') -File | Copy-Item -Destination $Destination -Force
Copy-Item -LiteralPath $pluginProbe -Destination $Destination -Force

$config = Get-Content -LiteralPath (Join-Path $RuntimeSource 'etc\OpenBoard.config') -Raw
$config = $config -replace '(?m)^\s*DataDirectory\s*=.*(?:\r?\n|$)', ''
# The upstream fallback config is also shipped; never leak its source data path.
[IO.File]::WriteAllText((Join-Path $Destination 'etc\OpenBoard.config'), $config, [Text.UTF8Encoding]::new($false))
if (!$UseDefaultDataDirectory) { $config = $config -replace '\[App\]', ('[App]' + "`r`nDataDirectory=" + $DataDirectory.Replace('\', '/')) }
foreach ($setting in @('EnableAutomaticSoftwareUpdates', 'EnableSoftwareUpdates', 'EnableStartupHints', 'UseMultiscreenMode')) {
    $config = $config -replace ("(?m)^" + $setting + '=.*'), ($setting + '=false')
}
$config = $config -replace '(?m)^StartMode=.*', 'StartMode=0'
$config = $config -replace '(?m)^AutoSaveIntervalInMinutes=.*', 'AutoSaveIntervalInMinutes=0'
[IO.File]::WriteAllText((Join-Path $Destination 'etc\PDFBoard.config'), $config, [Text.UTF8Encoding]::new($false))
Copy-Item -LiteralPath (Join-Path $RuntimeSource 'etc\OpenBoard.css') -Destination (Join-Path $Destination 'etc\PDFBoard.css') -Force
$iconNotices = Join-Path $Destination 'licenses\tabler-icons'
New-Item -ItemType Directory -Force -Path $iconNotices | Out-Null
Copy-Item -LiteralPath (Join-Path $projectRoot 'resources\pdfboard\LICENSE'), (Join-Path $projectRoot 'resources\pdfboard\SOURCE.md') -Destination $iconNotices -Force
$popplerData = Join-Path $projectRoot 'resources\poppler-data'
if (!(Test-Path -LiteralPath (Join-Path $popplerData 'cidToUnicode\Adobe-GB1'))) { throw 'Bundled Poppler encoding data is required.' }
New-Item -ItemType Directory -Force -Path (Join-Path $Destination 'resources\poppler-data') | Out-Null
Copy-Item -Path (Join-Path $popplerData '*') -Destination (Join-Path $Destination 'resources\poppler-data') -Recurse -Force

# Keep the complete, pinned font files and their licenses in every portable build.
$cjkFonts = Join-Path $projectRoot 'resources\cjk-fonts'
$cjkManifest = Get-Content -LiteralPath (Join-Path $cjkFonts 'manifest.json') -Raw | ConvertFrom-Json
foreach ($font in $cjkManifest.Fonts) {
    if ((Get-FileHash -LiteralPath (Join-Path $cjkFonts $font.File)).Hash -ne $font.SHA256) { throw "CJK fallback font hash mismatch: $($font.File)" }
}
Copy-Item -LiteralPath $cjkFonts -Destination (Join-Path $Destination 'resources') -Recurse -Force

$versionHeader = Get-Content -LiteralPath (Join-Path $projectRoot 'src/core/UBPDFBoardVersion.h') -Raw
$version = [regex]::Match($versionHeader, '#define PDFBOARD_VERSION "([^"]+)"').Groups[1].Value
$binaryVersion = (Get-Item -LiteralPath $binary).VersionInfo.ProductVersion
if ($binaryVersion -ne $version) { throw 'Rebuild: executable version differs from source version.' }
$sourceCommit = (& git -C $projectRoot rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { throw 'Cannot determine source commit.' }
$sourceDirty = [bool](& git -C $projectRoot status --porcelain --untracked-files=normal)
if ($LASTEXITCODE -ne 0) { throw 'Cannot determine source status.' }
Copy-Item -LiteralPath (Join-Path $projectRoot 'CHANGELOG.md') -Destination $Destination -Force
Copy-Item -LiteralPath (Join-Path $projectRoot 'resources/win/PDFBoard.ico') -Destination $Destination -Force
Copy-Item -LiteralPath (Join-Path $projectRoot 'LICENSE'),(Join-Path $projectRoot 'COPYRIGHT') -Destination $Destination -Force
$licenseMaterials = Join-Path $projectRoot 'resources\runtime-licenses'
$licenseStatus = Get-Content -LiteralPath (Join-Path $licenseMaterials 'STATUS.json') -Raw | ConvertFrom-Json
$licenseDestination = Join-Path $Destination 'licenses\runtime'
New-Item -ItemType Directory -Force -Path $licenseDestination | Out-Null
Copy-Item -Path (Join-Path $licenseMaterials '*') -Destination $licenseDestination -Recurse -Force
Copy-Item -LiteralPath (Join-Path $licenseMaterials 'THIRD-PARTY-NOTICES.txt'),(Join-Path $licenseMaterials 'SOURCE-REFERENCES.md') -Destination $Destination -Force
Add-Content -LiteralPath (Join-Path $Destination 'THIRD-PARTY-NOTICES.txt') -Encoding UTF8 -Value "`r`nChinese PDF fallback fonts: PDFBoardCJKSans / PDFBoardCJKSerif, derived from Noto CJK (OFL-1.1). Copyright, license, source commit, modifications and hashes: resources/cjk-fonts/SOURCE.md and manifest.json."
$manifest = [ordered]@{ Version = $version; Built = (Get-Date).ToString('o'); BinarySHA256 = (Get-FileHash $binary).Hash; Qt = '6.9.1 msvc2022_64'; Upstream = 'OpenBoard 1.7.7'; DataDirectory = $(if ($UseDefaultDataDirectory) { 'Qt AppLocalDataLocation/PDFBoard' } else { $DataDirectory }); DevelopmentPackage = $true }
$manifest['SourceCommit'] = $sourceCommit
$manifest['SourceDirty'] = $sourceDirty
$manifest['CjkFallbackFonts'] = $cjkManifest
$manifest['CompleteLicenseAudit'] = [bool]$licenseStatus.CompleteLicenseAudit
$manifest['LicenseStatusFile'] = 'licenses/runtime/STATUS.json'
if($BuildProfile) {
    $manifest['Qt']=$cfg.QtVersion+'; '+$dependencyRecord.Compiler+'; '+$dependencyRecord.Macro
    $manifest['BuildInputSHA256']=$appBuild.SourceInputSHA256
    $manifest['BuildProfile']=$cfg.Name
    $manifest['BuildProfileSHA256']=$cfg.ProfileSHA256
    $manifest['CompatibilityTarget']=$cfg.CompatibilityTarget
    $manifest['CompatibilityMinimumBuild']=$dependencyRecord.Compatibility.MinimumWindowsBuild
    $manifest['CompatibilityEvidence']=$dependencyRecord.Compatibility
    $manifest['CompatibilityStatus']='trial; see separate validation report; target is not a blanket compatibility claim'
    Copy-Item -LiteralPath $cfg.RuntimeManifest -Destination (Join-Path $Destination 'Support/compat-runtime.json')
    Add-Content -LiteralPath (Join-Path $Destination 'THIRD-PARTY-NOTICES.txt') -Encoding UTF8 -Value "`r`nCompatibility build: rebuilt QtBase 6.9.1, Zstandard 1.5.7 and Vulkan-Headers 1.3.296 records: licenses/runtime/qtbase-compat-6.9.1/SOURCE.md. Other runtime provenance remains as recorded in STATUS.json."
}
if ($ReleaseCandidate) {
    if ($sourceDirty) { throw 'Commit candidate source before staging.' }
    $manifest['DevelopmentPackage'] = $false
    $manifest['ReleaseStatus'] = 'candidate-awaiting-school-acceptance'
}
$manifest | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $Destination 'build-manifest.json') -Encoding UTF8
& python -I -S (Join-Path $PSScriptRoot 'portable_paths.py') compact $Destination
if ($LASTEXITCODE -ne 0) { throw 'Portable path budget or notice reference validation failed.' }
$portableFiles = Get-ChildItem -LiteralPath $Destination -Recurse -File | Where-Object { $_.Extension -in @('.exe','.dll') -or $_.Name -eq 'qt.conf' } | ForEach-Object {
    [ordered]@{ path = $_.FullName.Substring($Destination.TrimEnd('\').Length+1).Replace('\','/'); sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
}
$portableFiles | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $Destination 'Support\portable-files.json') -Encoding UTF8
Write-Output (Join-Path $Destination 'PDFBoard.exe')
