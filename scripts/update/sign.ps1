param([Parameter(Mandatory=$true)][string]$Payload,[Parameter(Mandatory=$true)][string]$Output,[Parameter(Mandatory=$true)][string]$Key)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Security
$rsa=New-Object Security.Cryptography.RSACryptoServiceProvider
$rsa.PersistKeyInCsp=$false
try {
 $private=[Security.Cryptography.ProtectedData]::Unprotect([Convert]::FromBase64String([IO.File]::ReadAllText($Key)),$null,[Security.Cryptography.DataProtectionScope]::CurrentUser)
 try {$rsa.ImportCspBlob($private)}finally{[Array]::Clear($private,0,$private.Length)}
 $signature=$rsa.SignData([IO.File]::ReadAllBytes($Payload),[Security.Cryptography.CryptoConfig]::MapNameToOID('SHA256'))
 [IO.File]::WriteAllText($Output,[Convert]::ToBase64String($signature))
} finally {$rsa.Dispose()}
