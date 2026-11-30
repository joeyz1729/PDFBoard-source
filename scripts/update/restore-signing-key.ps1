#Requires -Version 7
param(
    [Parameter(Mandatory=$true)][string]$Backup,
    [Parameter(Mandatory=$true)][string]$RecoveryCodeFile,
    [Parameter(Mandatory=$true)][string]$PublicHeader,
    [Parameter(Mandatory=$true)][string]$Destination
)
$ErrorActionPreference='Stop'
if(Test-Path -LiteralPath $Destination){throw 'Refusing to overwrite an existing key directory.'}
Add-Type -AssemblyName System.Security
Add-Type -TypeDefinition @'
using System.Security.Cryptography;
public static class PDFBoardKeyRecovery {
    public static void Import(RSA rsa, byte[] bytes, string password) {
        rsa.ImportEncryptedPkcs8PrivateKey(password, bytes, out int consumed);
        if(consumed != bytes.Length) throw new CryptographicException("Trailing backup data");
    }
}
'@
$rsa=[Security.Cryptography.RSACryptoServiceProvider]::new()
$rsa.PersistKeyInCsp=$false
$private=$null
try {
    $password=[IO.File]::ReadAllText([IO.Path]::GetFullPath($RecoveryCodeFile)).Trim()
    [PDFBoardKeyRecovery]::Import($rsa,[IO.File]::ReadAllBytes([IO.Path]::GetFullPath($Backup)),$password)
    $parameters=$rsa.ExportParameters($false)
    $modulus=[Convert]::ToHexString($parameters.Modulus).ToLowerInvariant()
    $expected=[regex]::Match([IO.File]::ReadAllText([IO.Path]::GetFullPath($PublicHeader)), 'PDFBOARD_UPDATE_RSA_MODULUS "([0-9a-f]+)"').Groups[1].Value
    if($modulus -ne $expected -or [Convert]::ToHexString($parameters.Exponent) -ne '010001'){throw 'Backup does not match the expected public key.'}
    $path=[IO.Path]::GetFullPath($Destination)
    New-Item -ItemType Directory -Path $path | Out-Null
    $acl=[Security.AccessControl.DirectorySecurity]::new()
    $acl.SetAccessRuleProtection($true,$false)
    foreach($sid in @([Security.Principal.WindowsIdentity]::GetCurrent().User,[Security.Principal.SecurityIdentifier]::new('S-1-5-18'))) {
        $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new($sid,'FullControl','ContainerInherit,ObjectInherit','None','Allow'))
    }
    Set-Acl -LiteralPath $path -AclObject $acl
    $private=$rsa.ExportCspBlob($true)
    $protected=[Security.Cryptography.ProtectedData]::Protect($private,$null,[Security.Cryptography.DataProtectionScope]::CurrentUser)
    [IO.File]::WriteAllText((Join-Path $path 'signing-key.dpapi'),[Convert]::ToBase64String($protected))
    Write-Output 'Encrypted backup restored and public key matched. No private data displayed.'
} finally {
    $password=$null
    if($null -ne $private){[Array]::Clear($private,0,$private.Length)}
    $rsa.Dispose()
}
