$ErrorActionPreference='Stop'
$base=$PSScriptRoot
$manifest=Join-Path $base 'Support\portable-files.json'
if (!(Test-Path -LiteralPath $manifest)) { Write-Output 'Integrity manifest missing'; exit 2 }
$records=Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
$bad=0
foreach($entry in $records) {
 $path=Join-Path $base $entry.path
 if (!(Test-Path -LiteralPath $path)) { Write-Output ('MISSING: '+$entry.path);$bad++;continue }
 $stream=[IO.File]::OpenRead($path);$hasher=[Security.Cryptography.SHA256]::Create()
 try { $actual=[BitConverter]::ToString($hasher.ComputeHash($stream)).Replace('-','') } finally { $stream.Dispose();$hasher.Dispose() }
 if ($actual -ne $entry.sha256) { Write-Output ('CHANGED OR INCOMPLETE: '+$entry.path);$bad++ }
}
Write-Output ('Portable file integrity: '+$records.Count+' checked; '+$bad+' mismatches')
exit $bad
