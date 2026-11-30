param(
    [Parameter(Mandatory=$true)][string]$RuntimeSource,
    [string]$Scale='1', [string]$Run='readiness',
    [switch]$SettingsOnly, [switch]$CopyOnly, [switch]$TempRootFailure,
    [string]$BuildProfile=''
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'hardening-test-support.ps1')
$root=Split-Path $PSScriptRoot -Parent
$source=(Resolve-Path -LiteralPath $RuntimeSource).Path
$sourceConfigHash=(Get-FileHash -LiteralPath (Join-Path $source 'etc/PDFBoard.config')).Hash
if (!(Test-Path -LiteralPath (Join-Path $source 'Qt6Core.dll')) -or !(Test-Path -LiteralPath (Join-Path $source 'build-manifest.json'))) { throw 'An actual staged candidate package is required' }
$results=New-TestRunDirectory (Join-Path $root 'build-baseline/hardening-runs') $Run $Scale
$runtime=Join-Path $results 'runtime'
Copy-Item -LiteralPath $source -Destination $runtime -Recurse
$libraries=@(Get-ChildItem -LiteralPath $source -Filter '*.dll' -Recurse | ForEach-Object {
    $relative=$_.FullName.Substring($source.Length).TrimStart('\','/')
    $original=(Get-FileHash -LiteralPath $_.FullName).Hash
    if((Get-FileHash -LiteralPath (Join-Path $runtime $relative)).Hash -ne $original){throw "Runtime copy mismatch: $relative"}
    @{Path=$relative;SHA256=$original}
})
Write-TestUtf8 (Join-Path $results 'runtime-libraries.json') (ConvertTo-Json -InputObject $libraries -Depth 4)
$binary=Join-Path $root 'build/win32/release/product/PDFBoardTests.exe'
if($BuildProfile) {
    . (Join-Path $PSScriptRoot 'build-profile.ps1')
    $cfg=Read-PDFBoardBuildProfile $BuildProfile
    $binary=Join-Path $cfg.OutputRoot 'products/tests/win32/release/product/PDFBoardTests.exe'
    $testBuild=Get-Content -LiteralPath (Join-Path $cfg.OutputRoot 'tests-build.json') -Raw | ConvertFrom-Json
    if($testBuild.BuildProfileSHA256 -ne $cfg.ProfileSHA256 -or $testBuild.SHA256 -ne (Get-FileHash -LiteralPath $binary).Hash){throw 'Test binary differs from its build record.'}
    $runtimeManifest=Get-Content -LiteralPath (Join-Path $source 'build-manifest.json') -Raw | ConvertFrom-Json
    if($runtimeManifest.BuildProfile -ne $cfg.Name -or $runtimeManifest.BuildProfileSHA256 -ne $cfg.ProfileSHA256) { throw 'Candidate runtime and test build profile do not match.' }
    if($testBuild.SourceCommit -ne $runtimeManifest.SourceCommit -or $testBuild.SourceInputSHA256 -ne $runtimeManifest.BuildInputSHA256 -or $testBuild.SourceDirty -ne $runtimeManifest.SourceDirty){throw 'Test binary and candidate were built from different source snapshots.'}
}
Copy-Item -LiteralPath $binary -Destination (Join-Path $runtime 'PDFBoard.exe') -Force
$hash=(Get-FileHash -LiteralPath $binary).Hash
$commit=git -C $root rev-parse HEAD
if($LASTEXITCODE -ne 0){throw 'Cannot resolve source commit'}
$dirty= [bool](git -C $root status --porcelain)
$runnerCommit=$commit
if($BuildProfile){$commit=$testBuild.SourceCommit;$dirty=$testBuild.SourceDirty}
$env:QT_SCALE_FACTOR=$Scale
$env:PATH="$runtime;C:\Windows\System32;C:\Windows"
$modes=if($TempRootFailure){@('normal','invalid','create','write')}else{@('classroom')}
$all=@()
foreach($mode in $modes){
    $case=if($TempRootFailure){Join-Path $results $mode}else{$results}
    $data=Join-Path $case 'lasso-test-data'
    New-Item -ItemType Directory -Path $data -Force | Out-Null
    Set-TestDataDirectory (Join-Path $runtime 'etc/PDFBoard.config') $data
    Write-TestUtf8 (Join-Path $data 'PDFBoardInterface.ini') "[General]`nPalmThresholdV2=true`nPalmEraserEnabled=true`nInk/Fountain=true`nInk/FountainTipPercent=200`nInk/FountainSensitivity=2`nInk/FountainSmoothing=true`n"
    $arguments=@('--shutdown-after-tests')
    if($SettingsOnly){$arguments+='--test-settings-only'}
    if($CopyOnly){$arguments+='--test-copy-only'}
    $expected=0; $reportName='lasso-results.json'
    if($TempRootFailure){
        $arguments=@('--test-session-startup',$mode,('"'+$data+'"'))
        $expected=if($mode -eq 'normal'){0}else{10}
        $reportName='startup-results.json'
    }
    $reportPath=Join-Path $data $reportName
    if(Test-Path -LiteralPath $reportPath){throw 'Fresh run unexpectedly contains a report'}
    $started=[DateTime]::UtcNow
    $process=Invoke-IsolatedTestProcess (Join-Path $runtime 'PDFBoard.exe') $arguments $runtime $case
    $timeout=$process.TimedOut
    $record=[ordered]@{RunId=(Split-Path (Split-Path $results) -Leaf);Scale=$Scale;Mode=$mode;StartedUtc=$started.ToString('o');EndedUtc=[DateTime]::UtcNow.ToString('o');SourceCommit=$commit;SourceDirty=$dirty;RuntimeSource=$source;RuntimeManifestSHA256=(Get-FileHash (Join-Path $source 'build-manifest.json')).Hash;TestBinarySHA256=$hash;ExitCode=$process.ExitCode;TimedOut=$timeout;Report=$reportPath;Passed=$false}
    $record.RunnerSourceCommit=$runnerCommit
    try {
        $report=Read-CurrentTestReport $reportPath $process.ExitCode $started $expected $timeout
        if(!$TempRootFailure -and (!$report.checks -or @($report.checks | Where-Object {$_.passed -ne $true}).Count)){throw 'Missing or failed checks'}
        $session=if($TempRootFailure){$report.sessionPath}else{
            $marker=Join-Path $data 'session-working-path.txt'
            if(Test-Path -LiteralPath $marker){[IO.File]::ReadAllText($marker)}else{''}
        }
        $record.SessionRemoved=(!$session -or !(Test-Path -LiteralPath $session))
        if(!$record.SessionRemoved){throw 'Session directory not removed after exit'}
        if($TempRootFailure -and (Test-Path -LiteralPath (Join-Path $data 'temp') -PathType Container)){
            if(@(Get-ChildItem -LiteralPath (Join-Path $data 'temp') -Filter 'PDFBoard-session-*').Count){throw 'Startup probe left a session directory'}
        }
        $record.Passed=$true
        if(!$TempRootFailure){$record.Checks=@($report.checks).Count;$record.Skipped=@($report.skipped).Count}
    } catch {$record.Error=$_.Exception.Message}
    Write-TestUtf8 (Join-Path $case 'process-result.json') ($record|ConvertTo-Json -Depth 6)
    $all+= $record
    if(!$record.Passed){throw "Test failed. Evidence: $case. $($record.Error)"}
    Write-Output "Passed $mode, scale $Scale. Evidence: $case"
}
Write-TestUtf8 (Join-Path $results 'run-summary.json') (ConvertTo-Json -InputObject @($all) -Depth 6)
if((Get-FileHash -LiteralPath (Join-Path $source 'etc/PDFBoard.config')).Hash -ne $sourceConfigHash){throw 'Source package configuration changed'}
Write-Output "Summary: $(Join-Path $results 'run-summary.json')"
