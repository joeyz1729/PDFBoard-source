param(
    [Parameter(Mandatory=$true)][string]$Package,
    [Parameter(Mandatory=$true)][string]$Output,
    [string]$QtSdk,
    [string]$ThirdParty
)
$ErrorActionPreference = 'Stop'
$packagePath = (Resolve-Path -LiteralPath $Package).Path.TrimEnd('\')
if (!(Test-Path -LiteralPath (Join-Path $packagePath 'PDFBoard.exe'))) { throw 'Expected a PDFBoard portable directory.' }
if (Test-Path -LiteralPath $Output) { throw 'Use a new output directory; old evidence is preserved.' }
New-Item -ItemType Directory -Path $Output | Out-Null
$utf8 = New-Object System.Text.UTF8Encoding($false)
$sourceFiles = @()
if ($QtSdk) { $sourceFiles += @(Get-ChildItem -LiteralPath $QtSdk -Recurse -File -Filter '*.dll') }
if ($ThirdParty) { $sourceFiles += @(Get-ChildItem -LiteralPath $ThirdParty -Recurse -File -Filter '*.dll') }
$inventory = @(Get-ChildItem -LiteralPath $packagePath -Recurse -File | Where-Object { $_.Extension -in @('.exe','.dll') } | ForEach-Object {
    $binary = $_
    $hash = (Get-FileHash -LiteralPath $binary.FullName -Algorithm SHA256).Hash
    $matches = @($sourceFiles | Where-Object { $_.Name -eq $binary.Name } | ForEach-Object {
        if ((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash -eq $hash) { $_.FullName }
    })
    [ordered]@{
        File = $binary.FullName.Substring($packagePath.Length + 1).Replace('\','/')
        Bytes = $binary.Length; SHA256 = $hash
        FileVersion = $binary.VersionInfo.FileVersion
        ProductVersion = $binary.VersionInfo.ProductVersion
        ExactLocalMatches = $matches
        # Version strings are evidence, not proof of source or license coverage.
        LicenseCoverage = 'Not determined by this inventory'
    }
})
$notices = @(Get-ChildItem -LiteralPath $packagePath -Recurse -File | Where-Object {
    $_.Name -match '^(LICENSE|LICENCE|COPYING|COPYRIGHT|NOTICE|SOURCE)(\.|$)'
} | ForEach-Object {
    [ordered]@{ File=$_.FullName.Substring($packagePath.Length + 1).Replace('\','/'); SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash }
})
$report = [ordered]@{
    CreatedUTC = [DateTime]::UtcNow.ToString('o'); Package = $packagePath
    CompleteLicenseAudit = $false
    Note = 'Private audit evidence: contains local paths. Do not put this report in a teacher package.'
    Binaries = $inventory; ExistingNoticeFiles = $notices
}
[IO.File]::WriteAllText((Join-Path (Resolve-Path -LiteralPath $Output).Path 'inventory.json'), ($report | ConvertTo-Json -Depth 8), $utf8)
Write-Output ('Inventoried {0} binaries and {1} notice files. License audit remains incomplete.' -f $inventory.Count, $notices.Count)
