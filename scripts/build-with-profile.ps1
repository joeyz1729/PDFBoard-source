param(
    [Parameter(Mandatory=$true)][string]$Profile,
    [ValidateSet('All','Product','Tests','UpdateTests')][string]$Target='All',
    [switch]$CompileOnly
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'build-profile.ps1')
$cfg=Read-PDFBoardBuildProfile $Profile -CompileOnly:$CompileOnly
$sourceRoot=Split-Path $PSScriptRoot -Parent
function Get-SourceIdentity {
    $commit=(& git -C $sourceRoot rev-parse HEAD).Trim()
    if($LASTEXITCODE -ne 0){throw 'Cannot resolve source commit'}
    $status=@(& git -C $sourceRoot status --porcelain --untracked-files=normal)
    if($LASTEXITCODE -ne 0){throw 'Cannot resolve source status'}
    $files=@(& git -C $sourceRoot -c core.quotepath=false ls-files --cached --others --exclude-standard)
    if($LASTEXITCODE -ne 0){throw 'Cannot enumerate build inputs'}
    $rows=@(foreach($file in ($files | Sort-Object -Unique)) {
        $path=Join-Path $sourceRoot $file
        if(Test-Path -LiteralPath $path -PathType Leaf){$file+':'+(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
        else {$file+':MISSING'}
    })
    $sha=[Security.Cryptography.SHA256]::Create()
    try {$fingerprint=([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes(($rows -join "`n"))))).Replace('-','')}
    finally {$sha.Dispose()}
    return @{Commit=$commit;Dirty=[bool]$status.Count;InputSHA256=$fingerprint}
}
$before=Get-SourceIdentity
$out=$cfg.OutputRoot
New-Item -ItemType Directory -Force -Path $out | Out-Null
$identity=Join-Path $out 'build-profile.json'
if(Test-Path -LiteralPath $identity) {
    $previous=Get-Content -LiteralPath $identity -Raw | ConvertFrom-Json
    if($previous.ProfileSHA256 -ne $cfg.ProfileSHA256) { throw 'This output belongs to another configuration. Use a new output directory.' }
} elseif(@(Get-ChildItem -LiteralPath $out -Force).Count) { throw 'Use an empty output directory for the first build.' }
[IO.File]::WriteAllText($identity,($cfg|ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))
$prefix=(& (Join-Path $cfg.QtRoot 'bin/qmake.exe') -query QT_INSTALL_PREFIX).Trim()
if($LASTEXITCODE -ne 0 -or [IO.Path]::GetFullPath($prefix).TrimEnd('\','/') -ne $cfg.QtRoot) { throw 'qmake resolves a different SDK prefix. Correct the isolated SDK qt.conf.' }
$version=(& (Join-Path $cfg.QtRoot 'bin/qmake.exe') -query QT_VERSION).Trim()
if($LASTEXITCODE -ne 0 -or $version -ne $cfg.QtVersion) { throw 'Qt version differs from the profile.' }
$lines=[Collections.Generic.List[string]]::new()
@('@echo off','setlocal',('call "'+$cfg.VcVars+'"'), 'if errorlevel 1 exit /b %errorlevel%', ('set "PATH='+$cfg.QtRoot+'\bin;%PATH%"')) | ForEach-Object {$lines.Add($_)}
function Add-Command([string]$command) { $lines.Add($command); $lines.Add('if errorlevel 1 exit /b %errorlevel%') }
# Keep QuaZip generated files and objects under the same configuration-bound output.
$quaBuild=Join-Path $out 'qmake-quazip'
New-Item -ItemType Directory -Force -Path $quaBuild | Out-Null
$quaLibrary=(Join-Path $out 'products/quazip/quazip.lib').Replace('\','/')
Add-Command ('cd /d "'+$quaBuild+'"')
Add-Command ('"'+$cfg.QtRoot+'\bin\qmake.exe" "'+(Join-Path $cfg.ThirdPartyRoot 'quazip/quazip.pro')+'" "QT+=core5compat" "CONFIG+=release" "CONFIG-=debug" -after "DESTDIR='+(Join-Path $out 'products/quazip').Replace('\','/')+'" "OBJECTS_DIR='+$quaBuild.Replace('\','/')+'/objects"')
Add-Command 'nmake /NOLOGO release'
$jobs=@()
if($Target -in @('All','Product')) {
    $jobs+=@(@{Name='app';Pro='OpenBoard.pro';ProductRoot='products/app'},@{Name='updater';Pro='updater/Updater.pro';ProductRoot='products/updater'},@{Name='plugin-probe';Pro='tools/plugin-probe/PluginProbe.pro';ProductRoot='products/plugin-probe'})
}
if($Target -in @('All','Tests')) { $jobs+=@{Name='tests';Pro='PDFBoardTests.pro';ProductRoot='products/tests'} }
if($Target -in @('All','UpdateTests')) {
    foreach($test in @('CoreTests','DownloadTests','StartupTests','FakeApp')){
        $jobs+=@{Name=$test;Pro=('tests/update/'+$test+'.pro');ProductRoot='products/update-tests'}
    }
}
foreach($job in $jobs) {
    $build=Join-Path $out ('qmake-'+$job.Name)
    New-Item -ItemType Directory -Force -Path $build | Out-Null
    Add-Command ('cd /d "'+$build+'"')
    Add-Command ('"'+$cfg.QtRoot+'\bin\qmake.exe" "'+(Join-Path $sourceRoot $job.Pro)+'" "CONFIG+=release" "CONFIG-=debug" "PDFBOARD_BUILD_ROOT='+(Join-Path $out $job.ProductRoot).Replace('\','/')+'" "THIRD_PARTY_PATH='+$cfg.ThirdPartyRoot.Replace('\','/')+'" "PDFBOARD_QUAZIP_LIBRARY='+$quaLibrary+'"')
    Add-Command ('nmake /NOLOGO'+$(if($job.Name -in @('app','tests')){' release'}else{''}))
}
$lines.Add('exit /b 0')
$batch=Join-Path $out ('build-'+$Target.ToLowerInvariant()+'.cmd')
[IO.File]::WriteAllLines($batch,$lines,[Text.UTF8Encoding]::new($false))
& $env:ComSpec /d /c $batch
if($LASTEXITCODE -ne 0) { throw "Isolated build failed: $LASTEXITCODE" }
$after=Get-SourceIdentity
if($before.Commit -ne $after.Commit -or $before.InputSHA256 -ne $after.InputSHA256){throw 'Source changed during build; rebuild before staging.'}
foreach($job in $jobs){
    $relative=switch($job.Name){
        'app' {'products/app/win32/release/product/OpenBoard.exe'}
        'tests' {'products/tests/win32/release/product/PDFBoardTests.exe'}
        'updater' {'products/updater/PDFBoardUpdater.exe'}
        'plugin-probe' {'products/plugin-probe/PDFBoardCheck.exe'}
        'CoreTests' {'products/update-tests/UpdateCoreTests.exe'}
        'DownloadTests' {'products/update-tests/DownloadTests.exe'}
        'StartupTests' {'products/update-tests/StartupTests.exe'}
        'FakeApp' {'products/update-tests/FakeApp.exe'}
    }
    $record=[ordered]@{SourceCommit=$before.Commit;SourceDirty=$before.Dirty;SourceInputSHA256=$before.InputSHA256;BuildProfileSHA256=$cfg.ProfileSHA256;QtVersion=$version;Product=$relative;SHA256=(Get-FileHash -LiteralPath (Join-Path $out $relative)).Hash;CompletedUtc=[DateTime]::UtcNow.ToString('o')}
    [IO.File]::WriteAllText((Join-Path $out ($job.Name+'-build.json')),($record|ConvertTo-Json),[Text.UTF8Encoding]::new($false))
}
