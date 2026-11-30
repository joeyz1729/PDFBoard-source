# Actual portable product smoke and locally signed install, only in disposable VMs.
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
if($env:COMPUTERNAME -notlike 'PB-COMPAT-*'){throw 'Disposable compatibility VM required'}
$id='product-'+[DateTime]::UtcNow.ToString('yyyyMMddHHmmss')+'-'+[Guid]::NewGuid().ToString('N')
$out=Join-Path 'C:\Compat\runs' $id
New-Item -ItemType Directory -Path $out | Out-Null
$serial=New-Object IO.Ports.SerialPort 'COM1',115200,'None',8,'One'
$serial.Open()
function Log([string]$text){$serial.WriteLine($text);Add-Content -LiteralPath "$out/summary.txt" -Value $text -Encoding UTF8}
$closeRecords=@()
function CloseProduct([Diagnostics.Process]$process) {
    if($process.Path -ne $script:exe){throw 'Close target differs from this isolated product path'}
    # Keep a handle before closing a detached child discovered via Get-Process.
    $null=$process.Handle
    $deadline=[DateTime]::UtcNow.AddSeconds(30)
    do {
        $process.Refresh()
        if($process.HasExited){throw 'Product exited before its window appeared'}
        if($process.MainWindowHandle -ne [IntPtr]::Zero){break}
        Start-Sleep -Milliseconds 100
    } while([DateTime]::UtcNow -lt $deadline)
    if($process.MainWindowHandle -eq [IntPtr]::Zero){throw 'Product window missing'}
    Start-Sleep -Seconds 2
    if(!$process.CloseMainWindow()){throw 'Could not request normal product close'}
    # A newly created blank classroom document also asks whether to save.
    # Exercise that real confirmation, restricted to this process and dialog.
    $deadline=[DateTime]::UtcNow.AddSeconds(30)
    $confirmed=$false;$dialogHandle=0
    $pidCondition=New-Object System.Windows.Automation.PropertyCondition ([System.Windows.Automation.AutomationElement]::ProcessIdProperty),$process.Id
    while(!$process.HasExited -and [DateTime]::UtcNow -lt $deadline) {
        if(!$confirmed) {
            # Qt exposes its owned modal Window below the main Window in UIA.
            $windows=[System.Windows.Automation.AutomationElement]::RootElement.FindAll([System.Windows.Automation.TreeScope]::Descendants,$pidCondition)
            $dialogs=@($windows | Where-Object {$_.Current.Name -eq '关闭 PDFBoard' -and $_.Current.ControlType -eq [System.Windows.Automation.ControlType]::Window})
            if($dialogs.Count -gt 1){throw 'Ambiguous save confirmation'}
            if($dialogs.Count -eq 1) {
                $buttons=@($dialogs[0].FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition) | Where-Object {$_.Current.Name -eq '不保存' -and $_.Current.ControlType -eq [System.Windows.Automation.ControlType]::Button -and $_.Current.IsEnabled})
                if($buttons.Count -ne 1){throw 'Expected one enabled discard button in save confirmation'}
                if($process.Path -ne $script:exe){throw 'Close target changed'}
                $dialogHandle=$dialogs[0].Current.NativeWindowHandle
                $invoke=$buttons[0].GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern)
                $confirmed=$true
                Log ('SAVE_CONFIRMATION_PID='+$process.Id+' HWND='+$dialogHandle)
                $invoke.Invoke()
            }
        }
        $null=$process.WaitForExit(100)
        $process.Refresh()
    }
    if(!$process.HasExited){throw 'Product did not close normally'}
    if($process.ExitCode -ne 0){throw "Product close failed: $($process.ExitCode)"}
    $script:closeRecords+=@{ProcessId=$process.Id;SaveConfirmationInvoked=$confirmed;DialogHandle=$dialogHandle;ExitCode=$process.ExitCode}
}
try {
    Log "EXPERIMENT_START=$id"
    $cv=Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    Log "FULL_BUILD=$($cv.CurrentBuild).$($cv.UBR)"
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    Add-Type -AssemblyName UIAutomationClient
    Add-Type -AssemblyName UIAutomationTypes
    $package=Join-Path $out 'package'
    [IO.Compression.ZipFile]::ExtractToDirectory((Join-Path $PSScriptRoot 'candidate.zip'),$package)
    $runtime=Join-Path $out '本地 测试运行库'
    Copy-Item -LiteralPath $package -Destination $runtime -Recurse
    . (Join-Path $PSScriptRoot 'hardening-test-support.ps1')
    $data=Join-Path $out 'lasso-test-data'
    New-Item -ItemType Directory -Path $data | Out-Null
    Set-TestDataDirectory (Join-Path $runtime 'etc/PDFBoard.config') $data
    $configHash=(Get-FileHash -LiteralPath (Join-Path $runtime 'etc/PDFBoard.config')).Hash
    $temp=Join-Path $out 'temp'
    New-Item -ItemType Directory -Path $temp | Out-Null
    $env:TEMP=$temp;$env:TMP=$temp
    $env:PATH="$runtime;C:\Windows\System32;C:\Windows"
    $env:QT_QPA_PLATFORM='windows';$env:QT_SCALE_FACTOR='1'
    $env:QT_PLUGIN_PATH=$runtime;$env:QT_QPA_PLATFORM_PLUGIN_PATH=Join-Path $runtime 'platforms'
    $exe=Join-Path $runtime 'PDFBoard.exe'
    $hash=(Get-FileHash -LiteralPath $exe).Hash
    $watch=[Diagnostics.Stopwatch]::StartNew()
    $app=Start-Process -FilePath $exe -WorkingDirectory $runtime -WindowStyle Hidden -PassThru
    $null=$app.Handle
    CloseProduct $app
    $watch.Stop()
    if(@(Get-ChildItem -LiteralPath $temp -Directory -Filter 'PDFBoard-session-*').Count){throw 'Product left a session after normal close'}
    Log 'NORMAL_PRODUCT_EXIT=0'
    $stage=Join-Path $out 'stage'
    New-Item -ItemType Directory -Path (Join-Path $stage 'files') | Out-Null
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'manifest.json') -Destination $stage
    $envelope=Get-Content -LiteralPath (Join-Path $stage 'manifest.json') -Raw | ConvertFrom-Json
    $payload=[Text.Encoding]::UTF8.GetString([Convert]::FromBase64String($envelope.payload)) | ConvertFrom-Json
    foreach($file in $payload.files) {
        # Independently restrict all local fixture paths, before the updater verifies the signature.
        if([IO.Path]::IsPathRooted($file.path) -or $file.path -match '(^|[/\\])\.\.($|[/\\])' -or $file.path.Contains(':')){throw 'Unsafe fixture path'}
        if([IO.Path]::GetExtension($file.path) -ieq '.config'){throw 'Fixture must not replace isolated data configuration'}
        $source=Join-Path $package $file.path
        if((Get-FileHash -LiteralPath $source).Hash -ne $file.sha256){throw 'Fixture manifest differs from actual package'}
        $target=Join-Path (Join-Path $stage 'files') $file.path
        New-Item -ItemType Directory -Force -Path (Split-Path $target) | Out-Null
        Copy-Item -LiteralPath $source -Destination $target
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'FakeApp.exe') -Destination $exe -Force
    [IO.File]::WriteAllText((Join-Path $runtime 'lesson.pdf'),'isolated sentinel')
    $runner=Join-Path $out 'runner'
    New-Item -ItemType Directory -Path $runner | Out-Null
    Get-ChildItem -LiteralPath $package -File | Where-Object {$_.Extension -eq '.dll' -or $_.Name -eq 'PDFBoardUpdater.exe'} | Copy-Item -Destination $runner
    # Normal download staging creates this directory before the updater locks it.
    New-Item -ItemType Directory -Force -Path (Join-Path $runtime '.pdfboard-update') | Out-Null
    $update=Start-Process -FilePath (Join-Path $runner 'PDFBoardUpdater.exe') -ArgumentList @('--root',('"'+$runtime+'"'),'--stage',('"'+$stage+'"'),'--quiet') -WorkingDirectory $runner -WindowStyle Hidden -RedirectStandardOutput (Join-Path $out 'updater-stdout.log') -RedirectStandardError (Join-Path $out 'updater-stderr.log') -PassThru
    $null=$update.Handle
    $updateExited=$update.WaitForExit(120000)
    $updateCode=if($updateExited){$update.ExitCode}else{$null}
    Log ('UPDATER_EXITED='+$updateExited+' EXIT_CODE='+$updateCode)
    if(!$updateExited -or $updateCode -ne 0){
        Log ('UPDATER_STDERR_BASE64='+[Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $out 'updater-stderr.log'))))
        throw 'Actual updater did not complete successfully'
    }
    $journalPath=Join-Path $runtime '.pdfboard-update/transaction.json'
    $journal=Get-Content -LiteralPath $journalPath -Raw | ConvertFrom-Json
    if($journal.state -ne 'healthy'){throw 'Installed product did not confirm healthy startup'}
    $products=@(Get-Process -Name PDFBoard -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq $exe})
    if($products.Count -ne 1){throw 'Expected exactly the installed product process'}
    CloseProduct $products[0]
    $journal=Get-Content -LiteralPath $journalPath -Raw | ConvertFrom-Json
    if($journal.state -ne 'healthy' -or (Get-FileHash -LiteralPath $exe).Hash -ne $hash){throw 'Installed product changed after close'}
    if([IO.File]::ReadAllText((Join-Path $runtime 'lesson.pdf')) -ne 'isolated sentinel'){throw 'Update modified unrelated teacher file'}
    if((Get-FileHash -LiteralPath (Join-Path $runtime 'etc/PDFBoard.config')).Hash -ne $configHash){throw 'Update modified isolated data configuration'}
    if(@(Get-ChildItem -LiteralPath $temp -Directory -Filter 'PDFBoard-session-*').Count){throw 'Installed product left a session'}
    $manifest=Get-Content -LiteralPath (Join-Path $package 'build-manifest.json') -Raw | ConvertFrom-Json
    $record=[ordered]@{RunId=$id;FullBuild="$($cv.CurrentBuild).$($cv.UBR)";Passed=$true;SourceCommit=$manifest.SourceCommit;SourceDirty=$manifest.SourceDirty;EXE_SHA256=$hash;PackageSHA256=(Get-FileHash (Join-Path $PSScriptRoot 'candidate.zip')).Hash;NormalExit=0;NormalStartupAndCloseMs=$watch.ElapsedMilliseconds;UpdaterExit=$update.ExitCode;StateAfterClose=$journal.state;SignedFiles=@($payload.files).Count;SessionRemoved=$true;IsolatedConfigPreserved=$true;OldApplicationWasTestFixture=$true;NetworkCondition='External harness must launch VM with no network adapter'}
    $record.CloseConfirmations=$closeRecords
    Write-TestUtf8 (Join-Path $out 'product-results.json') ($record|ConvertTo-Json -Depth 5)
    Log ('APP_LOG_BASE64='+[Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes(($record|ConvertTo-Json -Depth 5))))
    Log 'ALL_CASES_PASSED=True'
    Log 'EXPERIMENT_PROBE_FINISHED'
} catch {Log ('HARNESS_ERROR='+$_.Exception.Message);exit 1} finally {$serial.Close()}
