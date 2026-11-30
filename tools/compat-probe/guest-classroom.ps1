# Run only inside the disposable, disconnected compatibility VM.
param([string]$Scale='1',[switch]$Startup,[switch]$ExpectFailedShutdown,
      [ValidateRange(60000,900000)][int]$TimeoutMs=600000)
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
if($env:COMPUTERNAME -notlike 'PB-COMPAT-*'){throw 'This harness is restricted to the disposable compatibility VMs.'}
if($Startup -and $ExpectFailedShutdown){throw 'Startup and failed-shutdown probes are separate runs'}
$id='classroom-'+[DateTime]::UtcNow.ToString('yyyyMMddHHmmss')+'-'+[Guid]::NewGuid().ToString('N')
$out=Join-Path 'C:\Compat\runs' $id
New-Item -ItemType Directory -Path $out | Out-Null
$serial=New-Object IO.Ports.SerialPort 'COM1',115200,'None',8,'One'
$serial.Open()
function Log([string]$text){$serial.WriteLine($text);Add-Content -LiteralPath "$out/summary.txt" -Value $text -Encoding UTF8}
try {
    Log "EXPERIMENT_START=$id"
    $cv=Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    Log "FULL_BUILD=$($cv.CurrentBuild).$($cv.UBR)"
    Log ('SCREEN_SCALE='+$Scale)
    Log ('TEST_TIMEOUT_MS='+$TimeoutMs)
    if(Test-Path (Join-Path $PSScriptRoot 'VmDisplay.exe')){& (Join-Path $PSScriptRoot 'VmDisplay.exe') | ForEach-Object {Log $_};if($LASTEXITCODE -ne 0){throw 'VM display preparation failed'}}
    Log ('CJK_FONT_FILES='+((Get-ChildItem "$env:SystemRoot/Fonts" -File | Where-Object {$_.Name -match 'simsun|simhei|msyh|mingliu|meiryo|malgun'} | Select-Object -ExpandProperty Name) -join ','))
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $package=Join-Path $out 'package'
    [IO.Compression.ZipFile]::ExtractToDirectory((Join-Path $PSScriptRoot 'candidate.zip'),$package)
    $runtime=Join-Path $out 'runtime'
    Copy-Item -LiteralPath $package -Destination $runtime -Recurse
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'PDFBoardTests.exe') -Destination (Join-Path $runtime 'PDFBoard.exe') -Force
    . (Join-Path $PSScriptRoot 'hardening-test-support.ps1')
    $env:PATH="$runtime;C:\Windows\System32;C:\Windows"
    $env:QT_SCALE_FACTOR=$Scale
    $env:QT_QPA_PLATFORM='windows'
    $env:QT_QPA_PLATFORM_PLUGIN_PATH=Join-Path $runtime 'platforms'
    $env:QT_PLUGIN_PATH=$runtime
    $env:QT_QPA_GENERIC_PLUGINS=''
    $env:QT_QPA_PLATFORMTHEME=''
    $platform=$null
    if(Test-Path (Join-Path $PSScriptRoot 'QtCompatProbe.exe')) {
        Copy-Item (Join-Path $PSScriptRoot 'QtCompatProbe.exe') (Join-Path $runtime 'QtCompatProbe.exe')
        $probeDir=Join-Path $out 'platform';New-Item -ItemType Directory $probeDir | Out-Null
        $probe=Invoke-IsolatedTestProcess (Join-Path $runtime 'QtCompatProbe.exe') @('--render-to',(Join-Path $probeDir 'fonts.png')) $runtime $probeDir
        Log ('WIDGET_LOG_BASE64='+[Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $probeDir 'stdout.log'))))
        if($probe.ExitCode -ne 0 -or $probe.TimedOut){throw 'Platform, fonts, or loopback probe failed'}
        $platform=[IO.File]::ReadAllText((Join-Path $probeDir 'stdout.log')) | ConvertFrom-Json
        Log ('ACTUAL_DEVICE_PIXEL_RATIO='+$platform.screenDevicePixelRatio)
        Log ('ACTUAL_LOGICAL_SCREEN='+$platform.screenLogicalWidth+'x'+$platform.screenLogicalHeight)
    }
    $modes=if($Startup){@('normal','invalid','create','write')}else{@('classroom')}
    $all=@()
    foreach($mode in $modes){
        $case=Join-Path $out $mode
        $data=Join-Path $case 'lasso-test-data'
        New-Item -ItemType Directory -Path $data | Out-Null
        Set-TestDataDirectory (Join-Path $runtime 'etc/PDFBoard.config') $data
        Write-TestUtf8 (Join-Path $data 'PDFBoardInterface.ini') "[General]`nInk/Fountain=true`nInk/FountainTipPercent=200`nInk/FountainSensitivity=2`nInk/FountainSmoothing=true`n"
        $arguments=@('--shutdown-after-tests');$expected=0;$reportName='lasso-results.json'
        if($ExpectFailedShutdown){$arguments+='--test-failed-shutdown';$expected=2}
        if($Startup){$arguments=@('--test-session-startup',$mode,('"'+$data+'"'));$expected=if($mode -eq 'normal'){0}else{10};$reportName='startup-results.json'}
        $started=[DateTime]::UtcNow
        $process=Invoke-IsolatedTestProcess (Join-Path $runtime 'PDFBoard.exe') $arguments $runtime $case $TimeoutMs
        $record=[ordered]@{RunId=$id;FullBuild="$($cv.CurrentBuild).$($cv.UBR)";Scale=$Scale;Mode=$mode;StartedUtc=$started.ToString('o');EndedUtc=[DateTime]::UtcNow.ToString('o');ExitCode=$process.ExitCode;TimedOut=$process.TimedOut;TestBinarySHA256=(Get-FileHash (Join-Path $runtime 'PDFBoard.exe')).Hash;PackageSHA256=(Get-FileHash (Join-Path $PSScriptRoot 'candidate.zip')).Hash;Passed=$false}
        $record.ExpectedFailedShutdown=[bool]$ExpectFailedShutdown
        $record.TimeoutMs=$TimeoutMs
        $record.Platform=$platform
        try {
            if($ExpectFailedShutdown) {
                $reportPath=Join-Path $data $reportName
                if($process.TimedOut -or $process.ExitCode -ne 2){throw 'Failed test did not return 2 after normal teardown'}
                if(!(Test-Path -LiteralPath $reportPath) -or (Get-Item -LiteralPath $reportPath).LastWriteTimeUtc -lt $started){throw 'Missing or stale negative report'}
                $report=[IO.File]::ReadAllText($reportPath) | ConvertFrom-Json
                $failures=@($report.checks | Where-Object {$_.passed -ne $true})
                if($report.passed -ne $false -or $failures.Count -ne 1 -or $failures[0].check -ne 'intentional failure exercises normal test shutdown'){throw 'Unexpected assertion failure in shutdown probe'}
                $trace=[IO.File]::ReadAllText((Join-Path $data 'log/shutdown-timing.log'))
                if($trace -notmatch 'board closing complete' -or $trace -notmatch 'main window deleted'){throw 'Normal shutdown sequence not observed'}
            } else {
                $report=Read-CurrentTestReport (Join-Path $data $reportName) $process.ExitCode $started $expected $process.TimedOut
                if(!$Startup -and (!$report.checks -or @($report.checks | Where-Object {$_.passed -ne $true}).Count)){throw 'Missing or failed checks'}
            }
            $session=if($Startup){$report.sessionPath}else{[IO.File]::ReadAllText((Join-Path $data 'session-working-path.txt'))}
            $record.SessionRemoved=(!$session -or !(Test-Path -LiteralPath $session))
            if(!$record.SessionRemoved){throw 'Session directory remains after exit'}
            $record.Passed=$true
        } catch {$record.Error=$_.Exception.Message}
        $all+=$record
        Write-TestUtf8 (Join-Path $case 'process-result.json') ($record|ConvertTo-Json -Depth 6)
        Log ('APP_LOG_BASE64='+[Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes(($record|ConvertTo-Json -Depth 6))))
        if(Test-Path (Join-Path $data $reportName)){Log ('APP_LOG_BASE64='+[Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $data $reportName))))}
        else {Log ('APP_LOG_BASE64='+[Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $case 'stderr.log'))))}
        Log ('APP_LOG_BASE64='+[Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $case 'stderr.log'))))
        foreach($name in @('settings-native-geometry.json','update-native-geometry.json','log/shutdown-timing.log')) {
            $path=Join-Path $data $name
            if(Test-Path $path){Log ('APP_LOG_BASE64='+[Convert]::ToBase64String([IO.File]::ReadAllBytes($path)))}
        }
        foreach($name in @('settings-400x300.png','update-scroll-window.png','classroom-ui.png')) {
            $path=Join-Path $data $name
            if(Test-Path $path){Log ('SCREENSHOT_'+$name+'='+[Convert]::ToBase64String([IO.File]::ReadAllBytes($path)))}
        }
    }
    Log ('ALL_CASES_PASSED='+(@($all|Where-Object {!$_.Passed}).Count -eq 0))
    Log 'EXPERIMENT_PROBE_FINISHED'
} catch {Log ('HARNESS_ERROR='+$_.Exception.Message)} finally {$serial.Close()}
