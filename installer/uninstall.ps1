# Remove this copy of Halcyon Studio. Saved projects, backups and the keyboard are left alone.
param([switch]$Quiet)
$ErrorActionPreference = 'Stop'
$name = Split-Path $PSScriptRoot -Leaf
function Show($text, $buttons) {
    if ($Quiet) { return 'OK' }
    Add-Type -AssemblyName System.Windows.Forms
    [Windows.Forms.MessageBox]::Show($text, $name, $buttons)
}
$exe = Join-Path $PSScriptRoot 'Halcyon Studio.exe'
if (Get-Process 'Halcyon Studio' -ErrorAction SilentlyContinue | Where-Object Path -eq $exe) {
    $null = Show 'Halcyon Studio is open. Save your work, close it and uninstall again.' 'OK'
    exit 1
}
if ((Show "Uninstall $name?`n`nYour saved files and the keyboard will not change." 'OKCancel') -ne 'OK') { exit 1 }
# Only installed files go, so anything else saved in this folder survives. Version 0.1.0 added Read me.txt.
foreach ($file in 'Halcyon Studio.exe', 'vcruntime140.dll', 'version.txt', 'Studio LICENSE', 'Blood LICENSE', 'Blood THIRD-PARTY-NOTICES.md', 'Blood UNICODE-LICENSE.txt', 'Read me.txt', 'uninstall.ps1') {
    if (Test-Path -LiteralPath "$PSScriptRoot\$file") { Remove-Item -LiteralPath "$PSScriptRoot\$file" -Force }
}
$shortcut = Join-Path ([Environment]::GetFolderPath('Programs')) "$name.lnk"
if (Test-Path -LiteralPath $shortcut) { Remove-Item -LiteralPath $shortcut }
$key = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$name"
if (Test-Path $key) { Remove-Item $key }
Set-Location $env:TEMP
if (-not (Get-ChildItem -LiteralPath $PSScriptRoot -Force)) { Remove-Item -LiteralPath $PSScriptRoot }
$null = Show "$name was removed." 'OK'
