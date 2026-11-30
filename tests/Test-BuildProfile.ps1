param([Parameter(Mandatory=$true)][string]$OutputRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../scripts/build-profile.ps1')
$run=Join-Path $OutputRoot ([Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $run | Out-Null
$profile=[ordered]@{SchemaVersion=1;Name='test-profile';QtVersion='6.9.1';CompatibilityTarget='test';QtRoot="$run/sdk";ThirdPartyRoot="$run/deps";RuntimeSource="$run/runtime";OutputRoot="$run/output";VcVars="$run/vcvars.cmd";CompilerRuntime="$run/crt";Redistributable="$run/redist.exe";RuntimeManifest="$run/runtime.json"}
foreach($dir in @('sdk/bin','deps','runtime','crt')){New-Item -ItemType Directory -Path (Join-Path $run $dir) -Force|Out-Null}
foreach($file in @('sdk/bin/qmake.exe','deps/libs.pri','vcvars.cmd','redist.exe','runtime.json')){[IO.File]::WriteAllText((Join-Path $run $file),'fixture')}
$path=Join-Path $run 'profile.json'
$checks=[Collections.Generic.List[object]]::new()
function RunCase([string]$name,[string]$key,[string]$value,[bool]$valid){
    $copy=@{};foreach($k in $profile.Keys){$copy[$k]=$profile[$k]}
    if($key){$copy[$key]=$value}
    [IO.File]::WriteAllText($path,($copy|ConvertTo-Json),[Text.UTF8Encoding]::new($false))
    $accepted=$false;$detail=''
    try{$result=Read-PDFBoardBuildProfile $path;$accepted=$true;if(!$result.ProfileSHA256){throw 'No hash'}}catch{$detail=$_.Exception.Message}
    $checks.Add(@{Name=$name;Passed=($accepted -eq $valid);Detail=$detail})
}
RunCase 'valid isolated configuration' '' '' $true
RunCase 'SDK cannot be output' 'OutputRoot' "$run/sdk" $false
RunCase 'SDK child cannot be output' 'OutputRoot' "$run/sdk/build" $false
RunCase 'dependency ancestor cannot be output' 'OutputRoot' $run $false
RunCase 'runtime cannot be output' 'OutputRoot' "$run/runtime" $false
RunCase 'relative paths rejected' 'OutputRoot' 'relative' $false
RunCase 'shell metacharacters rejected' 'OutputRoot' "$run/unsafe&command" $false
RunCase 'unknown SDK rejected' 'QtRoot' "$run/missing" $false
RunCase 'missing manifest rejected' 'RuntimeManifest' "$run/missing.json" $false
RunCase 'invalid identity rejected' 'Name' '../escape' $false
$passed=@($checks|Where-Object {!$_.Passed}).Count -eq 0
[IO.File]::WriteAllText((Join-Path $run 'results.json'),(@{Passed=$passed;Checks=@($checks)}|ConvertTo-Json -Depth 6),[Text.UTF8Encoding]::new($false))
Write-Output "Passed=$passed Report=$run/results.json"
if(!$passed){exit 1}
