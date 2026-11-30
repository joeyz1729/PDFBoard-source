$ErrorActionPreference='Stop'
$base=$PSScriptRoot
$lines=[Collections.Generic.List[string]]::new()
function Report([string]$text){$lines.Add($text);Write-Host $text}
try {
    Report 'PDFBoard 环境检查'
    Report ('程序目录：'+$base)
    $cv=Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    $build=[int]$cv.CurrentBuildNumber
    Report ('Windows：'+$cv.ProductName+' '+$build+'.'+$cv.UBR)
    Report ('64 位系统：'+[Environment]::Is64BitOperatingSystem)
    $manifest=Get-Content -LiteralPath (Join-Path $base 'build-manifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    Report ('软件版本：'+$manifest.Version+'；Qt：'+$manifest.Qt)
    $minimum=17763
    if($manifest.CompatibilityMinimumBuild){$minimum=[int]$manifest.CompatibilityMinimumBuild}
    if(![Environment]::Is64BitOperatingSystem -or $build -lt $minimum){
        Report ('此包的目标为 64 位 Windows，最低系统内部版本为 '+$minimum+'。本机不在此范围内。')
    } else {
        Report '系统版本处于此包的目标范围内；这不代表运行库、驱动和课堂功能已经通过验证。'
        & (Join-Path $base 'VerifyPortable.ps1') | ForEach-Object {Report $_}
        if($LASTEXITCODE -ne 0){throw '文件校验失败。请将完整压缩包解压到新目录后重试。'}
        $env:PATH="$base;$env:SystemRoot\System32;$env:SystemRoot"
        $env:QT_PLUGIN_PATH=$base
        $env:QT_QPA_PLATFORM_PLUGIN_PATH=Join-Path $base 'platforms'
        $env:QT_QPA_PLATFORM='windows'
        $env:QT_QPA_GENERIC_PLUGINS=''
        $env:QT_QPA_PLATFORMTHEME=''
        $env:QT_DEBUG_PLUGINS='1'
        $env:QT_FORCE_STDERR_LOGGING='1'
        $info=New-Object Diagnostics.ProcessStartInfo
        $info.FileName=Join-Path $base 'PDFBoardCheck.exe'
        $info.WorkingDirectory=$base
        $info.UseShellExecute=$false
        $info.RedirectStandardOutput=$true
        $info.RedirectStandardError=$true
        $process=New-Object Diagnostics.Process
        $process.StartInfo=$info
        try {
            [void]$process.Start()
            $stdout=$process.StandardOutput.ReadToEndAsync();$stderr=$process.StandardError.ReadToEndAsync()
            $timeout=!$process.WaitForExit(30000)
            if($timeout){$process.Kill();$process.WaitForExit()}
            Report ($stdout.Result+"`r`n"+$stderr.Result)
            Report ('窗口插件检查退出码：'+$process.ExitCode+'；超时：'+$timeout)
            if(!$timeout -and $process.ExitCode -eq 0){Report '窗口插件初始化成功；仍需实际验证书写、加页和保存。'}
            else {Report '窗口插件初始化失败。请把本报告发给开发者；不能仅凭此错误判定系统版本过低。'}
        } finally {$process.Dispose()}
    }
} catch {Report ('检查未完成：'+$_.Exception.Message)}
$reportPath=Join-Path ([IO.Path]::GetTempPath()) ('PDFBoard-environment-'+[Guid]::NewGuid().ToString('N')+'.txt')
try {
    [IO.File]::WriteAllLines($reportPath,$lines,[Text.UTF8Encoding]::new($true))
    Write-Host ('报告已保存：'+$reportPath)
} catch {Write-Host '无法保存诊断报告，请拍下本窗口的提示。'}
