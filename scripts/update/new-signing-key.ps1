#Requires -Version 7
param(
    [Parameter(Mandatory=$true)][string]$Destination,
    [Parameter(Mandatory=$true)][string]$PublicHeader
)
$ErrorActionPreference='Stop'
if (Test-Path -LiteralPath $Destination) { throw 'Use a new secret directory; existing keys are never overwritten.' }
$destinationPath=[IO.Path]::GetFullPath($Destination)
New-Item -ItemType Directory -Path $destinationPath | Out-Null
# Protect the directory before writing secrets; children inherit this ACL.
$acl=[Security.AccessControl.DirectorySecurity]::new()
$acl.SetAccessRuleProtection($true,$false)
$sid=[Security.Principal.WindowsIdentity]::GetCurrent().User
foreach($identity in @($sid,[Security.Principal.SecurityIdentifier]::new('S-1-5-18'))) {
    $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new($identity,'FullControl','ContainerInherit,ObjectInherit','None','Allow'))
}
Set-Acl -LiteralPath $destinationPath -AclObject $acl
Add-Type -AssemblyName System.Security
Add-Type -TypeDefinition @'
using System.Security.Cryptography;
public static class PDFBoardKeyBackup {
    public static byte[] Export(RSA rsa, string password) {
        return rsa.ExportEncryptedPkcs8PrivateKey(password,
            new PbeParameters(PbeEncryptionAlgorithm.Aes256Cbc, HashAlgorithmName.SHA256, 600000));
    }
    public static void Restore(RSA rsa, byte[] bytes, string password) {
        rsa.ImportEncryptedPkcs8PrivateKey(password, bytes, out int consumed);
        if(consumed != bytes.Length) throw new CryptographicException("Trailing backup data");
    }
}
'@
$rsa=[Security.Cryptography.RSACryptoServiceProvider]::new(3072)
$rsa.PersistKeyInCsp=$false
$restored=[Security.Cryptography.RSACryptoServiceProvider]::new()
$restored.PersistKeyInCsp=$false
$private=$null
try {
    $private=$rsa.ExportCspBlob($true)
    $protected=[Security.Cryptography.ProtectedData]::Protect($private,$null,[Security.Cryptography.DataProtectionScope]::CurrentUser)
    [IO.File]::WriteAllText((Join-Path $destinationPath 'signing-key.dpapi'),[Convert]::ToBase64String($protected))
    $passwordBytes=[Security.Cryptography.RandomNumberGenerator]::GetBytes(32)
    $password=[Convert]::ToBase64String($passwordBytes)
    $encrypted=[PDFBoardKeyBackup]::Export($rsa,$password)
    [IO.File]::WriteAllBytes((Join-Path $destinationPath 'signing-key-backup.pk8'),$encrypted)
    [IO.File]::WriteAllText((Join-Path $destinationPath 'recovery-code.txt'),$password)
    # Restore without using DPAPI, then prove possession via a fresh signature.
    [PDFBoardKeyBackup]::Restore($restored,$encrypted,$password)
    $probe=[Security.Cryptography.RandomNumberGenerator]::GetBytes(32)
    $signature=$restored.SignData($probe,'SHA256')
    if (!$rsa.VerifyData($probe,'SHA256',$signature)) { throw 'Encrypted backup recovery verification failed.' }
    $parameters=$rsa.ExportParameters($false)
    if ([Convert]::ToHexString($parameters.Exponent) -ne '010001') { throw 'Unexpected RSA exponent' }
    $modulus=[Convert]::ToHexString($parameters.Modulus).ToLowerInvariant()
    $header="// SPDX-License-Identifier: GPL-3.0-only`n#pragma once`n#define PDFBOARD_UPDATE_RSA_MODULUS `"$modulus`"`n"
    [IO.File]::WriteAllText([IO.Path]::GetFullPath($PublicHeader),$header,[Text.UTF8Encoding]::new($false))
    $fingerprint=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($parameters.Modulus))
    [ordered]@{PublicModulusSHA256=$fingerprint;Bits=3072;EncryptedBackupRestoreVerified=$true;OfflineCopyCompleted=$false} |
        ConvertTo-Json | Set-Content -LiteralPath (Join-Path $destinationPath 'metadata.json') -Encoding utf8NoBOM
    Write-Output "Generated RSA-3072 key; encrypted backup restore verified. Public fingerprint: $fingerprint"
} finally {
    if($null -ne $private){[Array]::Clear($private,0,$private.Length)}
    $password=$null
    $rsa.Dispose();$restored.Dispose()
}
