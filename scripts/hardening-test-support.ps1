# Helpers shared by the runner and its headless tests (PowerShell 5.1 and 7).
function Write-TestUtf8([string]$Path, [string]$Text) {
    [IO.File]::WriteAllText($Path, $Text, [Text.UTF8Encoding]::new($false))
}

function Set-TestDataDirectory([string]$Path, [string]$Directory) {
    if (!$Directory.Replace('\','/').EndsWith('/lasso-test-data', [StringComparison]::OrdinalIgnoreCase)) { throw 'Unsafe test data directory' }
    $lines = [Collections.Generic.List[string]]::new()
    foreach ($line in [IO.File]::ReadAllLines($Path)) { $lines.Add($line) }
    $section = ''; $appHeaders = @(); $keys = @(); $insert = $lines.Count
    for ($i=0; $i -lt $lines.Count; $i++) {
        if ($lines[$i] -match '^\s*\[([^\]]+)\]\s*$') {
            if ($section -eq 'App') { $insert=$i }
            $section=$Matches[1].Trim()
            if ($section -eq 'App') { $appHeaders+= $i; $insert=$lines.Count }
        } elseif ($section -eq 'App' -and $lines[$i] -match '^\s*DataDirectory\s*=') { $keys+= $i }
    }
    if ($appHeaders.Count -gt 1 -or $keys.Count -gt 1) { throw 'Ambiguous App/DataDirectory configuration' }
    $value='DataDirectory='+$Directory.Replace('\','/')
    if ($keys.Count -eq 1) { $lines[$keys[0]]=$value }
    elseif ($appHeaders.Count -eq 1) { $lines.Insert($insert,$value) }
    else { $lines.Add('[App]'); $lines.Add($value) }
    Write-TestUtf8 $Path (($lines -join "`r`n")+"`r`n")
    $readback=[IO.File]::ReadAllLines($Path); $section=''; $actual=@()
    foreach ($line in $readback) {
        if ($line -match '^\s*\[([^\]]+)\]\s*$') { $section=$Matches[1].Trim() }
        elseif ($section -eq 'App' -and $line -match '^\s*DataDirectory\s*=\s*(.*)$') { $actual+=$Matches[1] }
    }
    if ($actual.Count -ne 1 -or $actual[0] -cne $Directory.Replace('\','/')) { throw 'DataDirectory readback mismatch' }
}

function New-TestRunDirectory([string]$Root, [string]$Run, [string]$Scale) {
    if ($Run -notmatch '^[a-zA-Z0-9_-]+$' -or $Scale -notin @('1','1.25','1.5','2')) { throw 'Invalid run name or scale' }
    $id=[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfff')+'-'+[Guid]::NewGuid().ToString('N')
    $path=Join-Path $Root "$Run/$id/scale-$Scale"
    New-Item -ItemType Directory -Path (Join-Path $path 'lasso-test-data') -ErrorAction Stop | Out-Null
    return $path
}

function Invoke-IsolatedTestProcess([string]$Executable, [string[]]$Arguments, [string]$Directory, [string]$LogRoot, [int]$TimeoutMs=240000) {
    $process=Start-Process -FilePath $Executable -ArgumentList $Arguments -WorkingDirectory $Directory -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $LogRoot 'stdout.log') -RedirectStandardError (Join-Path $LogRoot 'stderr.log')
    try {
        # Windows PowerShell 5.1 needs a retained process handle for ExitCode.
        $null=$process.Handle
        $timeout=!$process.WaitForExit($TimeoutMs)
        if($timeout){$process.Kill();$process.WaitForExit()}
        $code=$process.ExitCode
        return @{ExitCode=$code;TimedOut=$timeout}
    } finally { $process.Dispose() }
}

function Read-CurrentTestReport([string]$Path, $ExitCode, [DateTime]$Started, [int]$ExpectedExit=0, [bool]$TimedOut=$false) {
    if ($TimedOut) { throw 'Test process timed out' }
    if ($null -eq $ExitCode) { throw 'Process exit code unavailable' }
    if ($ExitCode -ne $ExpectedExit) { throw "Unexpected process exit: $ExitCode (expected $ExpectedExit)" }
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Test report missing: $Path" }
    if ((Get-Item -LiteralPath $Path).LastWriteTimeUtc -lt $Started) { throw 'Stale test report' }
    $report=[IO.File]::ReadAllText($Path) | ConvertFrom-Json -ErrorAction Stop
    if ($report.passed -isnot [bool] -or !$report.passed) { throw 'Test report did not pass' }
    return $report
}
