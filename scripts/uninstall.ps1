# RE6 Fps Unlock v1.2 uninstaller (Windows PowerShell 5+).
# Usage: powershell -ExecutionPolicy Bypass -File .\scripts\uninstall.ps1 -GameDir "X:\SteamLibrary\steamapps\common\Resident Evil 6"
# Removes only files with known hashes. A user-modified INI is preserved.
param([Parameter(Mandatory=$true)][string]$GameDir)
$ErrorActionPreference = 'Stop'
$expectedDll = '190EC759C1D8B9EF990D09A94637327FED4C86D6D860FA9708441B7D90C1897B'
$defaultIni = 'CF5D7737172B78A4FF4E0BC822E4A712F7DA80404142E4353528EFC7D7834C00'
if (Get-Process -Name BH6 -ErrorAction SilentlyContinue) { throw 'Close Resident Evil 6 before uninstalling.' }
$targetDll = Join-Path $GameDir 'dinput8.dll'
$targetIni = Join-Path $GameDir 'RE6FpsUnlock.ini'
$targetLog = Join-Path $GameDir 'RE6FpsUnlock.log'
if (Test-Path -LiteralPath $targetDll) {
  $hash = (Get-FileHash -LiteralPath $targetDll -Algorithm SHA256).Hash
  if ($hash -ne $expectedDll) { throw 'Refusing to delete an unknown dinput8.dll.' }
  Remove-Item -LiteralPath $targetDll -Force
  Write-Host 'Removed dinput8.dll.'
} else { Write-Host 'dinput8.dll is not installed in GameDir.' }
if (Test-Path -LiteralPath $targetIni) {
  $iniHash = (Get-FileHash -LiteralPath $targetIni -Algorithm SHA256).Hash
  if ($iniHash -eq $defaultIni) { Remove-Item -LiteralPath $targetIni -Force; Write-Host 'Removed default RE6FpsUnlock.ini.' }
  else { Write-Host 'Kept user-modified RE6FpsUnlock.ini. Delete it manually if no longer needed.' }
}
if (Test-Path -LiteralPath $targetLog) { Remove-Item -LiteralPath $targetLog -Force; Write-Host 'Removed RE6FpsUnlock.log.' }
Write-Host 'Uninstall complete. Original game files and game config.ini were not touched.'
