# Shared validation for explicit, isolated Windows builds. No implicit SDK search.
function Read-PDFBoardBuildProfile([string]$Path, [switch]$CompileOnly) {
    $resolved=(Resolve-Path -LiteralPath $Path).Path
    $profile=Get-Content -LiteralPath $resolved -Raw | ConvertFrom-Json
    if($profile.SchemaVersion -ne 1 -or $profile.Name -notmatch '^[a-zA-Z0-9._-]+$') { throw 'Invalid build profile identity.' }
    $keys = @('QtRoot','VcVars','ThirdPartyRoot','OutputRoot')
    if (!$CompileOnly) { $keys += 'RuntimeSource','CompilerRuntime','Redistributable','RuntimeManifest' }
    foreach($key in $keys) {
        $value=[string]$profile.$key
        if(!$value -or ![IO.Path]::IsPathRooted($value) -or $value -match '["%&|<>^\r\n]') { throw "Invalid absolute path: $key" }
        $profile.$key=[IO.Path]::GetFullPath($value).TrimEnd('\','/')
        if($key -ne 'OutputRoot' -and !(Test-Path -LiteralPath $profile.$key)) { throw "Missing profile input: $key" }
    }
    foreach($root in @($profile.QtRoot,$profile.ThirdPartyRoot,$profile.RuntimeSource) | Where-Object { $_ }) {
        if($profile.OutputRoot -eq $root -or $profile.OutputRoot.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase) -or $root.StartsWith($profile.OutputRoot+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Build output must be separate from dependencies and runtime.' }
    }
    if(!(Test-Path -LiteralPath (Join-Path $profile.QtRoot 'bin/qmake.exe')) -or !(Test-Path -LiteralPath (Join-Path $profile.ThirdPartyRoot 'libs.pri'))) { throw 'Profile SDK or third-party tree is incomplete.' }
    if(!$profile.QtVersion -or !$profile.CompatibilityTarget) { throw 'Profile must identify Qt and compatibility target.' }
    $profile | Add-Member -NotePropertyName ProfileSHA256 -NotePropertyValue (Get-FileHash -LiteralPath $resolved -Algorithm SHA256).Hash
    return $profile
}
