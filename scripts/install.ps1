# RE6 Fps Unlock v1.2 installer (Windows PowerShell 5+).
# Usage: powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1 -GameDir "X:\SteamLibrary\steamapps\common\Resident Evil 6"
param([Parameter(Mandatory=$true)][string]$GameDir)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$srcDll = Join-Path $repo 'dist\dinput8.dll'
$srcIni = Join-Path $repo 'dist\RE6FpsUnlock.ini'
$expectedDll = '190EC759C1D8B9EF990D09A94637327FED4C86D6D860FA9708441B7D90C1897B'
$oldV11 = '4C1F7554EA40AC9605C7414DB01EDF5B357251269AED6499D7F4D29BA51C7008'
$defaultIni = 'CF5D7737172B78A4FF4E0BC822E4A712F7DA80404142E4353528EFC7D7834C00'
$testedExe = 'B8BCEAF09272D5F30B89940737763AFA6DFB78647C81165AF1AA8A10D0AFEB35'
if ((Get-FileHash -LiteralPath $srcDll -Algorithm SHA256).Hash -ne $expectedDll) { throw 'Package dinput8.dll hash mismatch.' }
if ((Get-FileHash -LiteralPath $srcIni -Algorithm SHA256).Hash -ne $defaultIni) { throw 'Package RE6FpsUnlock.ini hash mismatch.' }
$exe = Join-Path $GameDir 'BH6.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "BH6.exe not found in GameDir: $GameDir" }
if (Get-Process -Name BH6 -ErrorAction SilentlyContinue) { throw 'Close Resident Evil 6 before installing.' }
if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $testedExe) {
  Write-Warning 'BH6.exe is not the tested v1.1.0.0 build; the DLL will refuse to patch unknown signatures.'
}
$targetDll = Join-Path $GameDir 'dinput8.dll'
$targetIni = Join-Path $GameDir 'RE6FpsUnlock.ini'
if (Test-Path -LiteralPath $targetDll) {
  $existing = (Get-FileHash -LiteralPath $targetDll -Algorithm SHA256).Hash
  if ($existing -eq $expectedDll) { Write-Host 'dinput8.dll already is v1.2.' }
  elseif ($existing -eq $oldV11) { Write-Host 'Updating dinput8.dll from v1.1 to v1.2...' }
  else { throw 'An unknown dinput8.dll already exists in GameDir. It was NOT overwritten.' }
}
Copy-Item -LiteralPath $srcDll -Destination $targetDll -Force
if ((Get-FileHash -LiteralPath $targetDll -Algorithm SHA256).Hash -ne $expectedDll) { throw 'DLL verification failed after copy.' }
if (Test-Path -LiteralPath $targetIni) {
  Write-Host 'Existing RE6FpsUnlock.ini kept unchanged (user settings are never overwritten).'
} else {
  Copy-Item -LiteralPath $srcIni -Destination $targetIni
  Write-Host 'Created default RE6FpsUnlock.ini (FPSLimit=500).'
}
Write-Host 'Installed RE6FpsUnlock v1.2. Launch the game through Steam.'
Write-Host 'Edit FPSLimit=30..1000 in RE6FpsUnlock.ini (0 = unlimited sentinel), then fully restart the game.'
