param([string]$OutputRoot = '')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../scripts/hardening-test-support.ps1')
if(!$OutputRoot){$OutputRoot=Join-Path (Split-Path $PSScriptRoot -Parent) 'build-baseline/runner-tests'}
$run=New-TestRunDirectory $OutputRoot 'runner' '1'
$checks=[Collections.Generic.List[object]]::new()
function Check([string]$Name,[scriptblock]$Body){
    try { & $Body; $checks.Add(@{name=$Name;passed=$true}) }
    catch { $checks.Add(@{name=$Name;passed=$false;error=$_.Exception.Message}) }
}
function MustFail([scriptblock]$Body){$failed=$false;try{& $Body|Out-Null}catch{$failed=$true};if(!$failed){throw 'Expected rejection'}}
$dir=Join-Path $run 'lasso-test-data'
$config=Join-Path $run 'config.ini'
foreach($sample in @("[App]`nDataDirectory=old`n[Other]`nDataDirectory=keep", "[App]`n DataDirectory = old`n[Other]`nX=1", "[App]`nX=1`n[Other]`nX=2", "[Other]`nDataDirectory=keep")){
    Check "config replacement/insertion: $sample" {
        Write-TestUtf8 $config $sample
        Set-TestDataDirectory $config $dir
        $text=[IO.File]::ReadAllText($config)
        if(!$text.Contains('DataDirectory='+$dir.Replace('\','/'))){throw 'Wrong data path'}
        $bytes=[IO.File]::ReadAllBytes($config)
        if($bytes.Length -ge 3 -and $bytes[0] -eq 239 -and $bytes[1] -eq 187 -and $bytes[2] -eq 191){throw 'Unexpected UTF8 BOM'}
        if($sample.Contains('keep') -and !$text.Contains('DataDirectory=keep')){throw 'Other section modified'}
    }
}
Check 'duplicate keys rejected' {Write-TestUtf8 $config "[App]`nDataDirectory=a`nDataDirectory=b";MustFail {Set-TestDataDirectory $config $dir}}
Check 'duplicate sections rejected' {Write-TestUtf8 $config "[App]`nX=1`n[App]`nY=1";MustFail {Set-TestDataDirectory $config $dir}}
Check 'unsafe directory rejected' {MustFail {Set-TestDataDirectory $config $run}}
Check 'repeat scale and run always isolated; old evidence retained' {
    $other=New-TestRunDirectory $OutputRoot 'runner' '1'
    if($other -eq $run -or !(Test-Path -LiteralPath $config)){throw 'Runs not isolated'}
}
Check 'run name cannot escape workspace' {MustFail {New-TestRunDirectory $OutputRoot '../outside' '1'}}
$report=Join-Path $dir 'results.json'
Check 'missing report rejected' {MustFail {Read-CurrentTestReport $report 0 ([DateTime]::UtcNow)}}
Check 'stale green rejected' {
    Write-TestUtf8 $report '{"passed":true}'
    (Get-Item -LiteralPath $report).LastWriteTimeUtc=[DateTime]::UtcNow.AddMinutes(-5)
    MustFail {Read-CurrentTestReport $report 0 ([DateTime]::UtcNow)}
}
Check 'invalid JSON rejected' {Write-TestUtf8 $report '{bad';MustFail {Read-CurrentTestReport $report 0 ([DateTime]::UtcNow.AddSeconds(-2))}}
Check 'string true is not a passing boolean' {Write-TestUtf8 $report '{"passed":"true"}';MustFail {Read-CurrentTestReport $report 0 ([DateTime]::UtcNow.AddSeconds(-2))}}
Check 'new green with abnormal process exit rejected' {Write-TestUtf8 $report '{"passed":true}';MustFail {Read-CurrentTestReport $report 2 ([DateTime]::UtcNow.AddSeconds(-2))}}
Check 'new red rejected' {Write-TestUtf8 $report '{"passed":false}';MustFail {Read-CurrentTestReport $report 0 ([DateTime]::UtcNow.AddSeconds(-2))}}
Check 'timeout rejects even a new green report' {Write-TestUtf8 $report '{"passed":true}';MustFail {Read-CurrentTestReport $report 0 ([DateTime]::UtcNow.AddSeconds(-2)) 0 $true}}
Check 'missing exit code cannot become zero' {Write-TestUtf8 $report '{"passed":true}';MustFail {Read-CurrentTestReport $report $null ([DateTime]::UtcNow.AddSeconds(-2))}}
# Real headless subprocesses model a report writer and a process that exits without a report.
$fake=Join-Path $run 'fake.ps1'
$fakeReport=Join-Path $dir 'child.json'
$hostExe=(Get-Process -Id $PID).Path
Write-TestUtf8 $fake 'param($Path,$Mode); if($Mode -eq "write"){[IO.File]::WriteAllText($Path,''{"passed":true}'')}; if($Mode -eq "crash"){exit 7}; if($Mode -eq "timeout"){Start-Sleep -Seconds 10}; exit 0'
Check 'actual successful child requires new report' {
    $start=[DateTime]::UtcNow
    $p=Invoke-IsolatedTestProcess $hostExe @('-NoProfile','-File',('"'+$fake+'"'),('"'+$fakeReport+'"'),'write') $run $run
    if($null -eq $p.ExitCode -or $p.ExitCode -ne 0){throw 'Exit zero not captured'}
    Read-CurrentTestReport $fakeReport $p.ExitCode $start|Out-Null
}
Check 'actual child exits without report cannot reuse previous green' {
    $start=[DateTime]::UtcNow.AddMilliseconds(1)
    $p=Invoke-IsolatedTestProcess $hostExe @('-NoProfile','-File',('"'+$fake+'"'),('"'+$fakeReport+'"'),'missing') $run $run
    MustFail {Read-CurrentTestReport $fakeReport $p.ExitCode $start}
}
Check 'actual failing child cannot reuse green' {
    $p=Invoke-IsolatedTestProcess $hostExe @('-NoProfile','-File',('"'+$fake+'"'),('"'+$fakeReport+'"'),'crash') $run $run
    if($null -eq $p.ExitCode -or $p.ExitCode -ne 7){throw 'Exit seven not captured'}
    MustFail {Read-CurrentTestReport $fakeReport $p.ExitCode ([DateTime]::UtcNow.AddMinutes(-1))}
}
Check 'actual timed-out child is rejected' {
    $p=Invoke-IsolatedTestProcess $hostExe @('-NoProfile','-File',('"'+$fake+'"'),('"'+$fakeReport+'"'),'timeout') $run $run 200
    if(!$p.TimedOut){throw 'Expected child timeout'}
    MustFail {Read-CurrentTestReport $fakeReport $p.ExitCode ([DateTime]::UtcNow.AddMinutes(-1)) 0 $p.TimedOut}
}
$result=@{passed=(@($checks|Where-Object {!$_.passed}).Count -eq 0);PowerShell=$PSVersionTable.PSVersion.ToString();checks=@($checks.ToArray())}
Write-TestUtf8 (Join-Path $run 'runner-results.json') ($result|ConvertTo-Json -Depth 5)
$result|ConvertTo-Json -Depth 5
Write-Output "Evidence: $run"
if(!$result.passed){exit 2}
